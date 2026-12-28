#pragma once
#define VOICE_SIZE (512u*1024u)
static u8 *recording;
static u32 audioBytes;
static char voiceResult[1024],voiceHost[32],voiceKey[65];
static bool voiceRussian;
static atomic_bool voiceCancel;
static int voiceError;
static bool voiceConfig(void){
 FILE*f=fopen(DIR "voice.cfg","r");if(!f)return false;
 int n=fscanf(f,"%31[0-9.] %64[0-9a-f]",voiceHost,voiceKey);fclose(f);
 struct in_addr a;
 return n==2&&strlen(voiceKey)==64&&inet_pton(AF_INET,voiceHost,&a)==1&&(ntohl(a.s_addr)&0xffc00000)==0x64400000;
}
static void clearVoice(void){
 if(recording){erase(recording,VOICE_SIZE);free(recording);recording=NULL;}
 erase(voiceResult,sizeof voiceResult);erase(voiceKey,sizeof voiceKey);audioBytes=0;
}
static bool voiceBytes(ts3ds_conn *conn,void *buf,size_t len,bool send,u64 until){
 u8 *pos=buf;
 while(len){
  if(voiceCancel||wake||osGetTime()>=until)return false;
  size_t chunk=len>4096?4096:len;
  ssize_t n=send?ts3ds_conn_write(conn,pos,chunk):ts3ds_conn_read(conn,pos,chunk);
  if(n>0){pos+=n;len-=n;}
  else if(n!=TS3DS_ERR_AGAIN)return false;
  int rc=ts3ds_poll(node);if(rc&&rc!=TS3DS_ERR_AGAIN)return false;
  if(n<=0)svcSleepThread(2000000);
 }
 return true;
}
static bool voiceRequest(void){
 ts3ds_conn *conn=NULL;voiceError=1;
 if(voiceCancel||!node||ts3ds_dial_tcp(node,voiceHost,34826,&conn)!=TS3DS_OK)return false;
 u8 header[74];memcpy(header,"RDS1",4);memcpy(header+4,voiceKey,64);
 memcpy(header+68,voiceRussian?"ru":"en",2);u32 size=htonl(audioBytes);memcpy(header+70,&size,4);
 u64 until=osGetTime()+22000;
 bool ok=voiceBytes(conn,header,74,true,until)&&voiceBytes(conn,recording,audioBytes,true,until)&&voiceBytes(conn,&size,4,false,until);
 erase(header,sizeof header);
 if(ok){
  size=ntohl(size);ok=false;
  if(!size)voiceError=2;
  else if(size>=sizeof voiceResult)voiceError=3;
  else if(voiceBytes(conn,voiceResult,size,false,until)){
   voiceResult[size]=0;ok=true;
   for(u32 i=0;i<size;i++)if((u8)voiceResult[i]<32||voiceResult[i]==127)ok=false;
  }
 }
 ts3ds_conn_close(conn);return ok;
}
static void voiceFinish(bool ok){
 if(voiceCancel)strcpy(status,L("Диктовка отменена","Dictation cancelled"));
 else if(!ok)strcpy(status,voiceError==2?L("Речь не слышна. Повторите","No speech. Try again"):
  voiceError==3?L("Фраза слишком длинная","Phrase too long"):L("Проверьте Rex3DS Voice на Mac","Check Rex3DS Voice on Mac"));
 else{
  int n=0;const char *v=draft;while(*v){rune(&v);n++;}
  v=voiceResult;while(*v){rune(&v);n++;}
  if(n+(*draft!=0)>240||strlen(draft)+strlen(voiceResult)+2>sizeof draft)strcpy(status,L("Не хватает места в черновике","Draft is full"));
  else{
   if(*draft)strcat(draft," ");
   strcat(draft,voiceResult);
   strcpy(status,L("Проверьте текст. A для вставки","Review text. A to paste"));
  }
 }
 clearVoice();dirty=true;
}
static void voicePanel(u8 *b,int seconds,int level,bool ru,bool tap){
 panel(b,0,0,320,240,0,SURFACE,CANVAS);
 panel(b,13,20,8,8,-4,0xef536e,0xef536e);
 textUI(b,29,13,180,1,INK,L("Диктовка","Dictation"),false);
 char buf[64];snprintf(buf,sizeof buf,"%s   %02d / 15 %s",ru?"RU":"EN",seconds,L("с","s"));
 textUI(b,198,16,109,0,SUB,buf,true);
 panel(b,13,48,294,95,9,T(WHITE,0x1b1d20),T(0xf4f3f5,0x1b1d20));
 for(int i=0;i<33;i++){
  int h=4+(i<level?(12+(i*37)%29):0);
  int c=i<level?mix(TEAL,PRIMARY,i*6):SELECTED;
  panel(b,30+8*i,91-h/2,4,h,2,c,c);
 }
 panel(b,26,127,268,3,1,SELECTED,SELECTED);
 if(seconds)panel(b,26,127,268*seconds/15,3,1,TEAL,TEAL);
 if(tap){
  tileButton(b,13,151,294,33,ru?L("X  Язык: русский","X  Language: Russian"):L("X  Язык: английский","X  Language: English"),false);
  padKey(b,164,193,143,34,'A',L("Распознать","Transcribe"),2);
 }else{
  textUI(b,13,154,294,0,SUB,L("Отпустите START для распознавания","Release START to transcribe"),true);
  padKey(b,164,193,143,34,'X',L("Язык","Language"),1);
 }
 padKey(b,13,193,143,34,'B',L("Отмена","Cancel"),0);
}
static u32 voiceTouch(int x,int y,bool tap){
 if(x<13||x>=307)return 0;
 if(tap&&y>=151&&y<184)return KEY_X;
 if(y>=193&&y<227){
  if(x<156)return KEY_B;
  if(x>=164)return tap?KEY_A:KEY_X;
 }
 return 0;
}
static bool captureVoice(bool tap){
 clearVoice();voiceCancel=false;dirty=true;
 if(!node||!online){strcpy(status,L("Сначала подключитесь к Rex","Connect to Rex first"));return false;}
 if(!voiceConfig()){strcpy(status,L("Добавьте voice.cfg с Mac на SD","Copy voice.cfg from Mac to SD"));clearVoice();return false;}
 recording=memalign(4096,VOICE_SIZE);
 if(!recording||R_FAILED(micInit(recording,VOICE_SIZE))){clearVoice();strcpy(status,L("Микрофон недоступен","Microphone unavailable"));return false;}
 voiceRussian=!english; // X overrides this recording only.
 if(R_FAILED(MICU_StartSampling(MICU_ENCODING_PCM16_SIGNED,MICU_SAMPLE_RATE_16360,0,micGetSampleDataSize()&~3u,false))){
  micExit();clearVoice();strcpy(status,L("Ошибка микрофона","Microphone error"));return false;
 }
 u64 start=osGetTime();bool cancel=true;
 while(aptMainLoop()){
  hidScanInput();u32 k=hidKeysDown();
  if(k&KEY_TOUCH){
   touchPosition t;hidTouchRead(&t);
   k|=voiceTouch(t.px,t.py,tap);
  }
  if((k&KEY_B)||wake)break;
  if(k&KEY_X)voiceRussian=!voiceRussian;
  u32 pos=micGetLastSampleOffset()&~1u;
  if(pos<=VOICE_SIZE-4&&pos>audioBytes)audioBytes=pos;
  int sec=(int)((osGetTime()-start)/1000);
  if((tap?!!(k&KEY_A):!(hidKeysHeld()&KEY_START))||sec>=15){cancel=false;break;}
  int peak=0;for(int j=(int)audioBytes/2-1;j>=0&&j>=(int)audioBytes/2-500;j--){
   int v=abs(((s16*)recording)[j]);if(v>peak)peak=v;
  }
  voicePanel(bottomFrame(),sec,peak>17500?35:peak/500,voiceRussian,tap);
  gfxFlushBuffers();gfxScreenSwapBuffers(GFX_BOTTOM,false);gspWaitForVBlank1();
 }
 MICU_StopSampling();micExit();
 if(cancel||audioBytes<6400){strcpy(status,cancel?L("Запись отменена","Recording cancelled"):L("Скажите фразу подольше","Speak a little longer"));clearVoice();return false;}
 strcpy(status,L("Распознаю на Mac... B для отмены","Transcribing on Mac... B to cancel"));return true;
}
