#pragma once
enum { CAM_W=400, CAM_H=240, CAM_N=CAM_W*CAM_H, CAM_BYTES=CAM_N*2 };
static void showFrame(const u8 *gray){
 u8 *t=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
 if(gray){
  for(int x=0;x<CAM_W;x++){
   u8 *dst=t+3*(x*240);
   for(int y=239;y>=0;y--){
    u8 value=gray[400*y+x];*dst++=value;*dst++=value;*dst++=value;
   }
  }
  for(int side=0;side<2;side++)for(int row=0;row<2;row++){
   int x=side?305:92,y=row?225:12;
   box(t,x-(side?15:0),y,18,3,0x71edcf);box(t,x,y-(row?15:0),3,18,0x71edcf);
  }
 }else{
  panel(t,0,0,400,240,0,CANVAS,SURFACE);
  rexIcon(t,158,46,84,rex84);
  textUI(t,5,155,390,1,INK,L("Сканирование QR","Scanning QR"),true);
 }
 gfxFlushBuffers();gfxScreenSwapBuffers(GFX_TOP,false);gspWaitForVBlank();
}
static void stopFrames(Handle *event){
 CAMU_StopCapture(PORT_CAM1);
 for(int i=0;i<30;i++){
  bool busy=false;if(R_FAILED(CAMU_IsBusy(&busy,PORT_CAM1))||!busy)break;
  svcSleepThread(5000000);
 }
 if(*event){svcCloseHandle(*event);*event=0;}
 CAMU_ClearBuffer(PORT_CAM1);
}
static void photoHelp(bool server,bool inner,const char *detail,bool ready){
 u8 *b=bottomFrame();
 panel(b,0,0,320,240,0,SURFACE,CANVAS);
 textUI(b,6,9,308,1,INK,server?"Rex / Pair with This Mac":"Tailscale",true);
 textUI(b,5,39,310,0,SUB,server?L("Направьте камеру на QR-код Rex","Point the camera at the Rex QR"):L("Код из Tailscale-QR.html","Code from Tailscale-QR.html"),true);
 textUI(b,4,65,312,0,TEAL,detail,true);
 if(ready){
  button(b,13,102,294,'A',L("Сделать фото","Take photo"),true);
  button(b,13,142,294,'Y',inner?L("Перейти на внешнюю камеру","Use outer camera"):L("Перейти на внутреннюю камеру","Use inner camera"),false);
  button(b,13,182,294,'B',L("Назад","Back"),false);
 }
 textUI(b,5,218,310,0,SUB,telemetry>=0?"Rex3DS 1.7.1   /   Wi-Fi Debug ON":"Rex3DS 1.7.1",true);
 gfxFlushBuffers();gfxScreenSwapBuffers(GFX_BOTTOM,false);gspWaitForVBlank1();
}
static void cameraState(bool inner,bool error){
 u8 *t=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
 panel(t,0,0,400,240,0,CANVAS,SURFACE);
 rexIcon(t,158,29,84,rex84);
 textUI(t,5,123,390,1,INK,inner?L("Внутренняя камера","Inner camera"):L("Внешняя камера","Outer camera"),true);
 textUI(t,5,154,390,0,SUB,error?L("Кадр не получен","No frame received"):L("Запуск камеры...","Starting camera..."),true);
 textUI(t,5,178,390,0,SUB,error?L("A  Повторить     Y  Сменить камеру","A  Retry     Y  Switch camera"):L("A  Снимок и распознавание QR","A  Take a photo and read QR"),true);
 gfxFlushBuffers();gfxScreenSwapBuffers(GFX_TOP,false);gspWaitForVBlank();
}
static void standbyScreen(bool inner){cameraState(inner,false);}
static void logPhoto(const char *phase,Result res,int retries,int inner){
 // Fixed diagnostic fields only. Never persist image data or decoded text.
 FILE *f=fopen("sdmc:/3ds/Rex3DS/camera.log","w");
 if(!f)return;
 fprintf(f,"Rex3DS 1.7.1\nstage=%s\nresult=%08lX\nretry=%d\ninner=%d\n",phase,(unsigned long)(u32)res,retries,inner);
 fclose(f);
}
static u32 cameraKeys(void){
 hidScanInput();u32 k=hidKeysDown();
 if(k&KEY_TOUCH){
  touchPosition pos;hidTouchRead(&pos);
  if(pos.px<13||pos.px>=307)return k;
  if(pos.py>=102&&pos.py<133)k|=KEY_A;
  if(pos.py>=142&&pos.py<173)k|=KEY_Y;
  if(pos.py>=182&&pos.py<213)k|=KEY_B;
 }
 return k;
}
static u32 preview(bool inner,u8 *gray,char detail[96]){
 const u32 camera=inner?SELECT_IN1:SELECT_OUT1;
 Handle events[2]={0};
 bool active=false,init=false,shown=false;
 const char *phase="MEMORY";Result err=1;
 u32 action=0;int attempt=0;u32 bytes=0;
 enum {STRIDE=(CAM_BYTES+4095)&~4095};
 u8 *capture=memalign(0x1000,2*STRIDE);
 if(!capture)goto done;
 #define PHOTO_CALL(label,expr) do{phase=label;err=(expr);traceEvent(phase,err,inner,attempt);if(R_FAILED(err))goto done;}while(0)
 PHOTO_CALL("CAM_INIT",camInit());init=true;
 PHOTO_CALL("SIZE",CAMU_SetSize(camera,SIZE_CTR_TOP_LCD,CONTEXT_A));
 PHOTO_CALL("FORMAT",CAMU_SetOutputFormat(camera,OUTPUT_RGB_565,CONTEXT_A));
 CAMU_SetFrameRate(camera,FRAME_RATE_15);
 CAMU_SetNoiseFilter(camera,true);
 CAMU_SetAutoExposure(camera,true);
 CAMU_SetAutoWhiteBalance(camera,true);
 PHOTO_CALL("ACTIVATE",CAMU_Activate(camera));active=true;
 PHOTO_CALL("ERROR_EVENT",CAMU_GetBufferErrorInterruptEvent(&events[1],PORT_CAM1));
 PHOTO_CALL("TRIM",CAMU_SetTrimming(PORT_CAM1,true));
 PHOTO_CALL("CENTER",CAMU_SetTrimmingParamsCenter(PORT_CAM1,CAM_W,CAM_H,CAM_W,CAM_H));
 PHOTO_CALL("MAX_BYTES",CAMU_GetMaxBytes(&bytes,CAM_W,CAM_H));
 PHOTO_CALL("TRANSFER",CAMU_SetTransferBytes(PORT_CAM1,bytes,CAM_W,CAM_H));

 while(attempt<3){
  int slot=0,frames=0;
  PHOTO_CALL("CLEAR",CAMU_ClearBuffer(PORT_CAM1));
  svcClearEvent(events[1]);
  GSPGPU_FlushDataCache(capture,2*STRIDE);
  PHOTO_CALL("RECEIVE",CAMU_SetReceiving(&events[0],capture,PORT_CAM1,CAM_BYTES,(s16)bytes));
  PHOTO_CALL("CAPTURE",CAMU_StartCapture(PORT_CAM1));
  u64 start=osGetTime();
  for(;;){
   if(!aptMainLoop()){action=KEY_B;goto done;}
   u32 k=cameraKeys();
   if(k&(KEY_B|KEY_START)){action=KEY_B;phase="CANCEL";goto done;}
   if(k&KEY_Y){action=KEY_Y;phase="SWITCH";goto done;}
   if((k&KEY_A)&&shown){action=KEY_A;phase="PHOTO";goto done;}
   s32 which=-1;
   err=svcWaitSynchronizationN(&which,events,2,false,16000000LL);
   if(err&&R_DESCRIPTION(err)==RD_TIMEOUT&&osGetTime()-start<2000)continue;
   if(err||which!=0){
    phase=err?"WAIT":"BUFFER";traceEvent(phase,err,inner,attempt);
    break;
   }
   svcCloseHandle(events[0]);events[0]=0;
   u16 *ready=(u16*)(capture+slot*STRIDE);slot^=1;
   // Queue a separate DMA target before rendering the completed frame.
   phase="RECEIVE";
   err=CAMU_SetReceiving(&events[0],capture+slot*STRIDE,PORT_CAM1,CAM_BYTES,(s16)bytes);
   if(R_FAILED(err))break;
   start=osGetTime();
   GSPGPU_InvalidateDataCache(ready,CAM_BYTES);
   for(int j=0;j<CAM_N;j++){
    u16 c=ready[j];gray[j]=(u8)(((c>>11)+((c>>5)&63)+(c&31))*2);
   }
   showFrame(gray);
   if(!shown)traceEvent("PREVIEW",0,inner,attempt);
   shown=true;
   if(++frames==15)attempt=0;
  }
  stopFrames(&events[0]);attempt++;
 }
done:
 if(active){stopFrames(&events[0]);CAMU_Activate(SELECT_NONE);}
 if(events[1])svcCloseHandle(events[1]);
 if(init)camExit();
 if(action)err=0;
 traceEvent("CAM_CLOSE",err,attempt,action==KEY_A);
 if(action==KEY_A)traceEvent("PHOTO",0,inner,attempt);
 if(!action){
  traceEvent("CAM_ERROR",err,inner,attempt);
  if(!strcmp(phase,"BUFFER"))strcpy(detail,L("BUFFER  Нет кадра. Попробуйте Y.","BUFFER  No frame. Try Y."));
  else snprintf(detail,96,"%s   0x%08lX",phase,(unsigned long)(u32)err);
 }
 if(capture){erase(capture,2*STRIDE);free(capture);}
 logPhoto(phase,err,attempt,inner);
 return action;
 #undef PHOTO_CALL
}
static bool readPhoto(const u8 *gray,bool server,char *key,bool *wrong){
 static struct quirc_code code;
 static struct quirc_data data;
 struct quirc *q=quirc_new();bool ok=false;
 if(q&&!quirc_resize(q,CAM_W,CAM_H)){
  u8 *dst=quirc_begin(q,NULL,NULL);
  memcpy(dst,gray,CAM_N);quirc_end(q);
  for(int i=0;i<quirc_count(q)&&!ok;i++){
   quirc_extract(q,i,&code);
   if(quirc_decode(&code,&data)){quirc_flip(&code);if(quirc_decode(&code,&data))continue;}
   ok=importQR(&data,server,key);if(!ok)*wrong=true;
  }
 }
 if(!ok&&q&&q->w==CAM_W&&tiltedQR(q,gray,&code,&data)){
  ok=importQR(&data,server,key);if(!ok)*wrong=true;
 }
 if(!ok&&gridDecode(gray,&code,&data)){
  ok=importQR(&data,server,key);if(!ok)*wrong=true;
 }
 if(q)quirc_destroy(q);
 erase(&data,sizeof data);erase(&code,sizeof code);
 return ok;
}
static bool scanQR(char *key,bool server){
 static u8 gray[CAM_N];
 bool inner=false,ok=false;
 char detail[96];
 gfxSet3D(false);dirty=true;
 if(gyro){HIDUSER_DisableGyroscope();gyro=false;}
 traceEvent("SCAN",0,server,0);
 const char *hint=L("Поместите весь QR в рамку","Fit the whole QR inside the frame");
 while(aptMainLoop()){
  standbyScreen(inner);
  photoHelp(server,inner,hint,true);
  u32 action=preview(inner,gray,detail);
  if(!action){
   cameraState(inner,true);photoHelp(server,inner,detail,true);
   while(aptMainLoop()){
    gspWaitForVBlank();action=cameraKeys()&(KEY_A|KEY_B|KEY_START|KEY_Y);
    if(action)break;
   }
   if(action==KEY_A)continue;
  }
  if(action&KEY_Y){inner=!inner;hint=L("Поместите весь QR в рамку","Fit the whole QR inside the frame");continue;}
  if(action!=KEY_A)break;
  bool wrong=false;
 // The camera is stopped and its handles are closed before any QR work.
  showFrame(gray);
  photoHelp(server,inner,L("Распознаю снимок...","Reading photo..."),false);
  ok=readPhoto(gray,server,key,&wrong);
  if(!ok&&inner){
   for(int y=0;y<CAM_H;y++)for(int x=0;x<CAM_W/2;x++){
    int i=y*CAM_W+x,j=(y+1)*CAM_W-1-x;
    u8 t=gray[i];gray[i]=gray[j];gray[j]=t;
   }
   ok=readPhoto(gray,server,key,&wrong);
  }
  erase(gray,sizeof gray);
  traceEvent(ok?"QR_OK":wrong?"QR_TYPE":"QR_MISS",0,server,inner);
  if(ok)break;
  hint=wrong?L("Другой тип QR. Проверьте код","Wrong QR type. Check the code"):L("Выровняйте QR и повторите снимок","Align the QR and press A again");
 }
 if(!ok)traceEvent("CANCEL",0,0,0);
 erase(gray,sizeof gray);
 standbyScreen(inner);
 return ok;
}
