#include <turbojpeg.h>
static u8 *jpegData;
static unsigned long jpegSize;
static bool stereoShot;
static void forgetPhoto(void){
 if(jpegData){erase(jpegData,jpegSize);tjFree(jpegData);}
 jpegData=NULL;jpegSize=0;
}
static bool encodePhoto(const u16 *pixels,bool pair){
 int width=CAM_W*(pair?2:1);
 u8 *rgb=malloc(width*CAM_H*3);
 if(!rgb)return false;
 u8 *d=rgb;
 for(int y=0;y<CAM_H;y++)for(int x=0;x<width;x++){
  u16 c=pixels[(x>=CAM_W?CAM_N:0)+y*CAM_W+x%CAM_W];
  *d++=(c>>11)*255/31;*d++=((c>>5)&63)*255/63;*d++=(c&31)*255/31;
 }
 tjhandle enc=tjInitCompress();
 bool ok=enc&&tjCompress2(enc,rgb,width,0,CAM_H,TJPF_RGB,&jpegData,&jpegSize,TJSAMP_420,90,TJFLAG_FASTDCT)==0;
 if(enc)tjDestroy(enc);
 erase(rgb,width*CAM_H*3);free(rgb);
 if(!ok)forgetPhoto();
 stereoShot=pair;return ok;
}
// Rex bytes streams use a binary HELLO, then binary chunks. An empty
// message half-closes our input. Only a normal remote close confirms delivery.
static bool photoReply(mbedtls_ssl_context *ch,bool welcome){
 u8 h[2],data[125];
 while(clockMs()<deadline){
  if(!wireBytes(ch,h,2,false)||h[1]>125||!wireBytes(ch,data,h[1],false))return false;
  if(h[0]==0x89){if(!sendWS(ch,10,data,h[1]))return false;continue;}
  if(h[0]==0x8a)continue;
  if(welcome)return h[0]==0x82&&h[1]==32&&data[0]==0x81;
  if(h[0]==0x82&&!h[1])continue;
  if(h[0]!=0x88||h[1]<2||data[0]!=3||data[1]!=232)return false;
  sendWS(ch,8,data,2);return true;
 }
 return false;
}
static bool reservePhoto(u8 hello[17]){
 u8 id[16];char ref[48],name[64],ticket[25];size_t n=0;
 if(mbedtls_ctr_drbg_random(&drbg,id,16))return false;
 id[6]=(id[6]&15)|64;id[8]=(id[8]&63)|128;
 strcpy(ref,"upload:");
 for(int i=0;i<16;i++){
  if(i==4||i==6||i==8||i==10)strcat(ref,"-");
  sprintf(ref+strlen(ref),"%02x",id[i]);
 }
 snprintf(name,sizeof name,"rex3ds-%s%.8s.jpg",stereoShot?"sbs-":"",ref+7);
 J *args=json_object_new_object();
 strval(args,"name",name);strval(args,"ref",ref);
 json_object_object_add(args,"size",json_object_new_int(jpegSize));
 J *res=blockMethod(sid,target,"upload_begin",args);
 if(!res)return false;
 const char *t=field(res,"ticket");
 bool ok=strlen(t)==22;
 if(ok){
  for(int i=0;i<22;i++)ticket[i]=t[i]=='-'?'+':t[i]=='_'?'/':t[i];
  strcpy(ticket+22,"==");hello[0]=1;
  ok=!mbedtls_base64_decode(hello+1,16,&n,(unsigned char*)ticket,24)&&n==16;
  erase(ticket,sizeof ticket);
 }
 json_object_put(res);return ok;
}
static bool sendPhoto(void){
 if(!jpegData||!jpegSize||!node||!tlsStarted)return false;
 mbedtls_ssl_context data;mbedtls_ssl_init(&data);
 ts3ds_conn *conn=NULL;u8 hello[17]={0};bool ok=false;
 // Keep the control channel attached. Its verified TLS configuration and
 // random generator are shared under the same wire lock as ordinary RPCs.
 if(!reservePhoto(hello))goto out;
 if(ts3ds_dial_tcp(node,address,443,&conn)!=TS3DS_OK){
  char host[64]={0};size_t len=strcspn(address,".");
  if(!len||len>=sizeof host)goto out;
  memcpy(host,address,len);
  if(ts3ds_dial_tcp(node,host,443,&conn)!=TS3DS_OK)goto out;
 }
 if(mbedtls_ssl_setup(&data,&cfgTLS)||mbedtls_ssl_set_hostname(&data,address))goto out;
 mbedtls_ssl_set_bio(&data,conn,txTLS,rxTLS,NULL);
 deadline=clockMs()+20000;int rc;
 do{rc=mbedtls_ssl_handshake(&data);}while(retryTLS(rc));
 if(rc||mbedtls_ssl_get_verify_result(&data)||!openWS(&data,address,true))goto out;
 if(!sendWS(&data,2,hello,17)||!photoReply(&data,true))goto out;
 deadline=clockMs()+30000;
 for(size_t pos=0;pos<jpegSize;pos+=8192){
  size_t left=jpegSize-pos;
  if(!sendWS(&data,2,jpegData+pos,left>8192?8192:left))goto out;
 }
 ok=sendWS(&data,2,NULL,0)&&photoReply(&data,false);
out:
 erase(hello,sizeof hello);mbedtls_ssl_free(&data);
 if(conn)ts3ds_conn_close(conn);
 return ok;
}
