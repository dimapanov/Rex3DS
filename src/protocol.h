#pragma once
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>
#include <json-c/json.h>
#include <mbedtls/ssl.h>
#include <mbedtls/entropy.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/base64.h>
#include <mbedtls/sha1.h>
#include "roots.h"
static void erase(void *p,size_t n){volatile unsigned char *v=p;while(n--)*v++=0;}
#include "tailnet.h"
typedef struct json_object J;
static const char *field(J *o,const char *k){
 const char *v=o?json_object_get_string(json_object_object_get(o,k)):NULL;
 return v?v:"";
}
static void strval(J *o,const char *k,const char *s){json_object_object_add(o,k,json_object_new_string(s));}
static bool validId(const char *v,const char *prefix){
 size_t n=strlen(prefix);return !strncmp(v,prefix,n)&&strlen(v)==n+36&&strspn(v+n,"0123456789abcdefABCDEF-")==36;
}
static bool parseHost(const char *url,char host[128]){
 if(!strncasecmp(url,"https://",8))url+=8;
 size_t n=strlen(url);if(n&&url[n-1]=='/')n--;
 if(n>=4&&!memcmp(url+n-4,":443",4))n-=4;
 if(n<10||n>126||strncasecmp(url+n-7,".ts.net",7))return false;
 unsigned label=0,dots=0;
 for(size_t i=0;i<n;i++){
  unsigned char ch=url[i];
  if(ch>='A'&&ch<='Z')ch+=32;
  if(ch=='.'){if(!label||url[i-1]=='-')return false;label=0;dots++;}
  else if((ch>='a'&&ch<='z')||(ch>='0'&&ch<='9')||(ch=='-'&&label)){if(++label>63)return false;}
  else return false;
  host[i]=ch;
 }
 host[n]=0;return dots==3;
}
static mbedtls_ssl_context ssl;
static mbedtls_ssl_config cfgTLS;
static mbedtls_entropy_context entropy;
static mbedtls_ctr_drbg_context drbg;
static mbedtls_x509_crt trust;
static bool tlsStarted;
static uint64_t deadline;
static unsigned req;
static uint64_t clockMs(void){
 struct timeval t;gettimeofday(&t,NULL);return (uint64_t)t.tv_sec*1000+t.tv_usec/1000;
}
static void closeRex(void){
 if(tlsStarted){
  mbedtls_ssl_free(&ssl);mbedtls_ssl_config_free(&cfgTLS);mbedtls_x509_crt_free(&trust);
  mbedtls_ctr_drbg_free(&drbg);mbedtls_entropy_free(&entropy);tlsStarted=false;
 }
 dropTunnel();
}
// Count plaintext Rex WebSocket traffic, excluding VPN and TLS overhead.
static atomic_uint rxTotal,txTotal;
static int rxTLS(void *ctx,unsigned char *p,size_t len){
 ssize_t n=ts3ds_conn_read((ts3ds_conn*)ctx,p,len);
 return n==TS3DS_ERR_AGAIN?MBEDTLS_ERR_SSL_WANT_READ:n<0?MBEDTLS_ERR_SSL_CONN_EOF:(int)n;
}
static int txTLS(void *ctx,const unsigned char *p,size_t len){
 ssize_t n=ts3ds_conn_write((ts3ds_conn*)ctx,p,len);
 return n==TS3DS_ERR_AGAIN?MBEDTLS_ERR_SSL_WANT_WRITE:n<0?MBEDTLS_ERR_SSL_CONN_EOF:(int)n;
}
static atomic_bool suspendIO,droppedIO;
static Thread uiThread;
static bool retryTLS(int r){
 if(suspendIO){droppedIO=true;return false;}
 if(threadGetCurrent()==uiThread){
  if(aptShouldJumpToHome()){aptHandleJumpToHome();return false;}
  if(aptShouldClose())return false;
 }
 if((r!=MBEDTLS_ERR_SSL_WANT_WRITE&&r!=MBEDTLS_ERR_SSL_WANT_READ)||clockMs()>deadline)return false;
 int rc=ts3ds_poll(node);if(rc&&rc!=TS3DS_ERR_AGAIN)return false;
 usleep(2000);return true;
}
static bool wireBytes(mbedtls_ssl_context *channel,void *data,size_t n,bool writing){
 unsigned char *p=data;
 while(n){
  if(suspendIO){droppedIO=true;return false;}
  int done=writing?mbedtls_ssl_write(channel,p,n):mbedtls_ssl_read(channel,p,n);
  if(done>0){atomic_fetch_add_explicit(writing?&txTotal:&rxTotal,done,memory_order_relaxed);p+=done;n-=done;}
  else if(!retryTLS(done))return false;
 }
 return true;
}
static bool sendWS(mbedtls_ssl_context *channel,int type,const void *data,size_t n){
 if(n>65535)return false;
 unsigned char h[8]={128|type,128};int k=2;
 if(n<126)h[1]|=n;
 else{h[1]|=126;h[2]=n>>8;h[3]=n;k=4;}
 if(mbedtls_ctr_drbg_random(&drbg,h+k,4))return false;
 unsigned char small[768];
 unsigned char *buf=n+k+4<=sizeof small?small:malloc(n+k+4);if(!buf)return false;
 memcpy(buf,h,k+4);
 for(size_t i=0;i<n;i++)buf[k+4+i]=((const unsigned char*)data)[i]^h[k+i%4];
 bool ok=wireBytes(channel,buf,n+k+4,true);if(buf!=small)free(buf);return ok;
}
static char message[1048577];
static J *recvWS(void){
 size_t used=0;bool fragmented=false;
 while(clockMs()<=deadline){
  unsigned char h[2],data[125];if(!wireBytes(&ssl,h,2,false)||(h[0]&112)||(h[1]&128))return NULL;
  int type=h[0]&15;uint64_t n=h[1]&127;
  if(n>=126){
   int bytes=n==126?2:8;
   if(!wireBytes(&ssl,data,bytes,false))return NULL;
   n=0;for(int i=0;i<bytes;i++)n=n*256+data[i];
  }
  if(type>=8){
   if(n>125||!wireBytes(&ssl,data,n,false)||type==8)return NULL;
   if(type==9&&!sendWS(&ssl,10,data,n))return NULL;
   continue;
  }
  if(type!=(fragmented?0:1)||n>sizeof(message)-1-used||!wireBytes(&ssl,message+used,n,false))return NULL;
  used+=n;fragmented=true;
  if(h[0]&128){message[used]=0;return json_tokener_parse(message);}
 }
 return NULL;
}
static bool openWS(mbedtls_ssl_context *channel,const char *host,bool data){
 const char *proto=data?"rex.data.bytes.v1":"rex.control.v1";
 unsigned char rnd[16],key64[32],sha[20],expected[32];size_t n;
 if(mbedtls_ctr_drbg_random(&drbg,rnd,16)||mbedtls_base64_encode(key64,sizeof key64,&n,rnd,16))return false;
 char h[4096],combo[80];
 snprintf(combo,sizeof combo,"%s258EAFA5-E914-47DA-95CA-C5AB0DC85B11",key64);
 if(mbedtls_sha1_ret((unsigned char*)combo,strlen(combo),sha)||mbedtls_base64_encode(expected,sizeof expected,&n,sha,20))return false;
 snprintf(h,sizeof h,"GET /api/%s HTTP/1.1\r\nHost: %s\r\nConnection: Upgrade\r\nUpgrade: websocket\r\nSec-WebSocket-Protocol: %s\r\nSec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\n\r\n",data?"data":"control",host,proto,key64);
 if(!wireBytes(channel,h,strlen(h),true))return false;
 for(n=0;n<sizeof h-1;n++){
  if(!wireBytes(channel,h+n,1,false))return false;
  if(n>=3&&!memcmp(h+n-3,"\r\n\r\n",4))break;
 }
 if(n>=sizeof h-1||strncmp(h,"HTTP/1.1 101 ",13))return false;
 h[n+1]=0;bool matched=false,protocol=false;
 char *save=NULL;
 for(char *p=strtok_r(h,"\r\n",&save);p;p=strtok_r(NULL,"\r\n",&save)){
  if(!strncasecmp(p,"Sec-WebSocket-Accept: ",22))matched=!strcmp(p+22,(char*)expected);
  if(!strncasecmp(p,"Sec-WebSocket-Protocol: ",24))protocol=!strcmp(p+24,proto);
 }
 return matched&&protocol;
}
static int rexConnect(const char *host){
 char shortName[64]={0};size_t len=strcspn(host,".");
 if(!len||len>=sizeof shortName)return -1;
 memcpy(shortName,host,len);
 if(!networkProgress(6))return -1;
 int r=ts3ds_dial_tcp(node,host,443,&tunnel);
 // Short names help only if the network map lacks the qualified name.
 if(r==TS3DS_ERR_NETWORK&&strstr(ts3ds_last_error(node),"not found in")&&networkProgress(0))
  r=ts3ds_dial_tcp(node,shortName,443,&tunnel);
 if(r!=TS3DS_OK)return -1;
 if(!networkProgress(7))return -2;
 tlsStarted=true;
 mbedtls_ssl_init(&ssl);mbedtls_ssl_config_init(&cfgTLS);mbedtls_ctr_drbg_init(&drbg);mbedtls_entropy_init(&entropy);mbedtls_x509_crt_init(&trust);
 if(mbedtls_ctr_drbg_seed(&drbg,mbedtls_entropy_func,&entropy,(const unsigned char*)"Rex3DS",6)||
    mbedtls_x509_crt_parse_der(&trust,root0,sizeof root0)||mbedtls_x509_crt_parse_der(&trust,root1,sizeof root1)||
    mbedtls_ssl_config_defaults(&cfgTLS,MBEDTLS_SSL_IS_CLIENT,MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT))return -2;
 mbedtls_ssl_conf_authmode(&cfgTLS,MBEDTLS_SSL_VERIFY_REQUIRED);
 mbedtls_ssl_conf_min_version(&cfgTLS,3,3);
 mbedtls_ssl_conf_rng(&cfgTLS,mbedtls_ctr_drbg_random,&drbg);
 mbedtls_ssl_conf_ca_chain(&cfgTLS,&trust,NULL);
 if(mbedtls_ssl_setup(&ssl,&cfgTLS)||mbedtls_ssl_set_hostname(&ssl,host))return -2;
 mbedtls_ssl_set_bio(&ssl,tunnel,txTLS,rxTLS,NULL);
 deadline=clockMs()+25000;
 do{r=mbedtls_ssl_handshake(&ssl);}while(retryTLS(r)&&networkProgress(0));
 if(r||mbedtls_ssl_get_verify_result(&ssl))return -2;
 if(!networkProgress(8)||!openWS(&ssl,host,false))return -3;
 const char *hello="{\"type\":\"hello\",\"client\":{\"kind\":\"cli\",\"platform\":\"3ds\",\"name\":\"Rex3DS\",\"version\":\"1.7.2\"},\"api_revision\":31}";
 if(!sendWS(&ssl,1,hello,strlen(hello)))return -4;
 J *reply=recvWS();
 bool ok=reply&&!strcmp(field(reply,"type"),"welcome")&&!strcmp(field(reply,"protocol"),"rex.control.v1");
 if(reply)json_object_put(reply);
 return ok?0:-4;
}
static J *timedRPC(const char *method,J *args,unsigned timeoutMs){
 J *o=json_object_new_object();char id[24];snprintf(id,sizeof id,"rp-%u",++req);
 strval(o,"type","request");strval(o,"method",method);strval(o,"id",id);
 if(args)json_object_object_add(o,"payload",args);
 const char *s=json_object_to_json_string_ext(o,JSON_C_TO_STRING_PLAIN);
 deadline=clockMs()+timeoutMs;
 bool ok=tlsStarted&&sendWS(&ssl,1,s,strlen(s));json_object_put(o);
 if(!ok)return NULL;
 while(clockMs()<deadline){
  J *reply=recvWS();if(!reply)return NULL;
  if(!strcmp(field(reply,"id"),id)&&!strcmp(field(reply,"type"),"response")){
   J *payload=json_object_get(json_object_object_get(reply,"payload"));json_object_put(reply);return payload;
  }
  json_object_put(reply);
 }
 return NULL;
}
static J *rpc(const char *method,J *args){return timedRPC(method,args,20000);}
static J *sessionArg(const char *id){J *a=json_object_new_object();strval(a,"session_id",id);return a;}
static J *blockMethod(const char *sid,const char *bid,const char *method,J *args){
 J *a=sessionArg(sid);strval(a,"block_id",bid);strval(a,"method",method);
 if(args)json_object_object_add(a,"args",args);
 return rpc("block.method",a);
}
static bool succeeded(J *o){if(!o)return false;json_object_put(o);return true;}
static bool putText(const char *s,const char *b,const char *v){
 J *a=json_object_new_object();strval(a,"data",v);return succeeded(blockMethod(s,b,"write",a));
}
static bool sendKey(const char *s,const char *b,const char *input){
 // One terminal erase byte, one request. Never retry a destructive key.
 if(!strcmp(input,"backspace"))return putText(s,b,"\x7f");
 const char *key=input,*mods="",*text="";char name[16];int cp=0;
 if(!strncmp(key,"ctrl+",5)){mods="ctrl";key+=5;}
 if(!strncmp(key,"shift+",6)){mods="shift";key+=6;}
 if(strlen(key)==1){cp=*key;snprintf(name,sizeof name,"key_%c",*key);key=name;}
 else if(!strcmp(key,"space")){text=" ";cp=32;}
 else if(!strcmp(key,"pageup"))key="page_up";
 else if(!strcmp(key,"pagedown"))key="page_down";
 else if(!strcmp(key,"up")||!strcmp(key,"down")||!strcmp(key,"left")||!strcmp(key,"right")){
  snprintf(name,sizeof name,"arrow_%s",key);key=name;
 }
 for(int i=0;i<2;i++){
  J *a=sessionArg(s),*e=json_object_new_object(),*p=json_object_new_object();
  strval(a,"block_id",b);strval(e,"type","key");strval(p,"key",key);strval(p,"mods",mods);
  strval(p,"consumed_mods","");strval(p,"text",i?"":text);strval(p,"action",i?"release":"press");
  json_object_object_add(p,"unshifted_codepoint",json_object_new_int(cp));
  json_object_object_add(p,"composing",json_object_new_boolean(false));
  json_object_object_add(e,"payload",p);json_object_object_add(a,"event",e);
  if(!succeeded(rpc("block.event",a)))return false;
 }
 return true;
}
static bool snapshot(const char *s,const char *b,char *dst,size_t cap){
 J *arg=json_tokener_parse("{\"format\":\"vt\",\"trim\":true,\"extra_cursor\":true,\"max_bytes\":131072}");
 J *doc=blockMethod(s,b,"format",arg);if(!doc)return false;
 const char *body=field(doc,"content");
 size_t len=strlen(body);
 if(!json_object_get_boolean(json_object_object_get(doc,"eof"))&&json_object_object_get(doc,"id")){
  int total=json_object_get_int(json_object_object_get(doc,"total"));
  int id=json_object_get_int(json_object_object_get(doc,"id"));
  json_object_put(doc);
  arg=json_object_new_object();
  json_object_object_add(arg,"id",json_object_new_int(id));
  json_object_object_add(arg,"offset",json_object_new_int(total>29000?total-29000:0));
  json_object_object_add(arg,"max_bytes",json_object_new_int(196608));
  doc=blockMethod(s,b,"blob_read",arg);if(!doc)return false;
  body=field(doc,"data");len=strlen(body);
 }
 if(len>=cap)body+=len-cap+1;
 strcpy(dst,body);json_object_put(doc);return true;
}
