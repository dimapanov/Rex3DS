#include "upload.h"
static void photoScreen(int mode,bool review,const char *error){
 u8 *b=bottomFrame();
 panel(b,0,0,320,240,0,SURFACE,CANVAS);
 const char *title=mode==2?L("Стереопара","Stereo pair"):mode?L("Внутренняя камера","Inner camera"):L("Внешняя камера","Outer camera");
 textUI(b,13,13,294,1,INK,title,false);
 textUI(b,13,41,294,0,SUB,panelTitle,false);
 textUI(b,13,67,294,0,error?PRIMARY:SUB,error?error:review?L("Вставить путь в терминал без Enter","Paste path into terminal without Enter"):mode==2?"JPEG   800 x 240   SBS":"JPEG   400 x 240",false);
 padKey(b,13,102,294,31,'A',error?L("Повторить","Retry"):review?L("Отправить","Send"):L("Снять","Capture"),2);
 if(review)padKey(b,13,142,294,31,'Y',L("Переснять","Retake"),0);
 else{
  padKey(b,13,142,142,31,'Y',mode==1?L("Внешняя","Outer"):L("Внутренняя","Inner"),0);
  padKey(b,165,142,142,31,'X',mode==2?"2D":"3D",0);
 }
 padKey(b,13,182,294,31,'B',L("Отмена","Cancel"),0);
 gfxFlushBuffers();gfxScreenSwapBuffers(GFX_BOTTOM,false);gspWaitForVBlank1();
}
static u32 shotKey(bool review){
 u32 k=cameraKeys();
 if(!review&&(k&KEY_TOUCH)&&(k&KEY_Y)){
  touchPosition p;hidTouchRead(&p);
  if(p.px>=165)k=(k&~KEY_Y)|KEY_X;
  else if(p.px>=155)k&=~KEY_Y;
 }
 if(k&(KEY_B|KEY_START))return KEY_B;
 if(!review&&(k&KEY_X))return KEY_X;
 if(k&KEY_Y)return KEY_Y;
 return k&KEY_A;
}
static void displayShot(const u16 *pic,int eyes){
 for(int i=0;i<eyes;i++){
  u8 *dst=gfxGetFramebuffer(GFX_TOP,i?GFX_RIGHT:GFX_LEFT,NULL,NULL);
  for(int x=0;x<CAM_W;x++)for(int y=CAM_H-1;y>=0;y--){
   u16 c=pic[i*CAM_N+y*CAM_W+x];
   *dst++=(c&31)*255/31;*dst++=((c>>5)&63)*255/63;*dst++=(c>>11)*255/31;
  }
 }
 gfxFlushBuffers();gfxScreenSwapBuffers(GFX_TOP,eyes==2);gspWaitForVBlank();
}
static u32 liveShot(int mode,u16 *pic,char *error){
 int eyes=mode==2?2:1;
 u32 cameras=mode==2?SELECT_OUT1_OUT2:mode?SELECT_IN1:SELECT_OUT1;
 u32 ports=eyes==2?PORT_BOTH:PORT_CAM1,bytes=0,action=0;
 bool init=false,active=false,shown=false;
 Handle receive[2]={0};
 enum {STRIDE=(CAM_BYTES+4095)&~4095};
 u8 *dma=memalign(4096,STRIDE*eyes*2);
 if(!dma){strcpy(error,L("Недостаточно памяти","Not enough memory"));return 0;}
 Result rc=0;
 #define SHOT(expr) do{rc=(expr);if(R_FAILED(rc))goto done;}while(0)
 SHOT(camInit());init=true;
 SHOT(CAMU_SetSize(cameras,SIZE_CTR_TOP_LCD,CONTEXT_A));
 SHOT(CAMU_SetOutputFormat(cameras,OUTPUT_RGB_565,CONTEXT_A));
 CAMU_SetFrameRate(cameras,FRAME_RATE_15);
 CAMU_SetNoiseFilter(cameras,true);CAMU_SetAutoExposure(cameras,true);CAMU_SetAutoWhiteBalance(cameras,true);
 SHOT(CAMU_GetMaxBytes(&bytes,CAM_W,CAM_H));
 for(int i=0;i<eyes;i++)SHOT(CAMU_SetTrimming(i?PORT_CAM2:PORT_CAM1,false));
 SHOT(CAMU_SetTransferBytes(ports,bytes,CAM_W,CAM_H));
 SHOT(CAMU_Activate(cameras));active=true;
 SHOT(CAMU_ClearBuffer(ports));
 if(eyes==2)SHOT(CAMU_SynchronizeVsyncTiming(SELECT_OUT1,SELECT_OUT2));
 GSPGPU_FlushDataCache(dma,STRIDE*eyes*2);
 int slot=0;
 for(int i=0;i<eyes;i++)SHOT(CAMU_SetReceiving(&receive[i],dma+i*STRIDE,i?PORT_CAM2:PORT_CAM1,CAM_BYTES,(s16)bytes));
 SHOT(CAMU_StartCapture(ports));
 u64 start=osGetTime();
 while(aptMainLoop()){
  u32 k=shotKey(false);
  if(k&&(shown||k!=KEY_A)){action=k;goto done;}
  s32 which=-1;
  rc=svcWaitSynchronizationN(&which,receive,eyes,true,16000000LL);
  if(R_DESCRIPTION(rc)==RD_TIMEOUT&&osGetTime()-start<2500)continue;
  if(R_FAILED(rc))goto done;
  for(int i=0;i<eyes;i++){
   svcCloseHandle(receive[i]);receive[i]=0;
   SHOT(CAMU_SetReceiving(&receive[i],dma+((slot^1)*eyes+i)*STRIDE,i?PORT_CAM2:PORT_CAM1,CAM_BYTES,(s16)bytes));
   u8 *src=dma+(slot*eyes+i)*STRIDE;
   GSPGPU_InvalidateDataCache(src,CAM_BYTES);
   memcpy(pic+i*CAM_N,src,CAM_BYTES);
  }
  slot^=1;displayShot(pic,eyes);shown=true;start=osGetTime();
 }
 action=KEY_B;
done:
 if(active){
  CAMU_StopCapture(ports);
  for(int i=0;i<30;i++){
   bool busy=false;if(R_FAILED(CAMU_IsBusy(&busy,ports))||!busy)break;
   svcSleepThread(5000000);
  }
  CAMU_ClearBuffer(ports);CAMU_Activate(SELECT_NONE);
 }
 for(int i=0;i<eyes;i++)if(receive[i])svcCloseHandle(receive[i]);
 if(init)camExit();
 erase(dma,STRIDE*eyes*2);free(dma);
 if(!action)snprintf(error,80,L("Ошибка камеры  0x%08lX","Camera error  0x%08lX"),(unsigned long)rc);
 return action;
 #undef SHOT
}
static bool takePhoto(void){
 int mode=0;bool ok=false;
 u16 *pic=malloc(2*CAM_BYTES);
 if(!pic){strcpy(status,L("Недостаточно памяти","Not enough memory"));return false;}
 if(gyro){HIDUSER_DisableGyroscope();gyro=false;}
 strcpy(status,L("Готово","Done"));
 while(aptMainLoop()){
  gfxSet3D(mode==2);
  char error[80]={0};
  photoScreen(mode,false,NULL);
  u32 k=liveShot(mode,pic,error);
  bool review=k==KEY_A;
  if(review||!k){
   photoScreen(mode,review,review?NULL:error);
   k=0;
   while(aptMainLoop()&&!k){gspWaitForVBlank();k=shotKey(review);}
   if(!k||k==KEY_B)break;
   if(review&&k==KEY_A){
    ok=encodePhoto(pic,mode==2);
    strcpy(status,ok?L("Отправляю фото...","Sending photo..."):L("Ошибка JPEG","JPEG failed"));
    break;
   }
   if(review||k==KEY_A)continue;
  }
  if(k==KEY_X)mode=mode==2?0:2;
  else if(k==KEY_Y)mode=mode==1?0:1;
  else break;
 }
 gfxSet3D(false);dirty=true;erase(pic,2*CAM_BYTES);free(pic);
 return ok;
}
