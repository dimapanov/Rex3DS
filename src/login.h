#pragma once
#include "qrcodegen.h"
static u64 loginDeadline,stageBegan,lastTick;
static int networkStage;
static void recordStage(int stage,int result){
 traceEvent("NET",result,stage,registered);
 FILE *f=fopen(DIR "network.log","w");
 if(f){fprintf(f,"Rex3DS 1.7.2\nstage=%d\nresult=%d\n",stage,result);fclose(f);}
}
static bool loginCancelled,loginTimeout,loginBlocked;
static bool trustedLogin(const char *url){
 const char prefix[]="https://login.tailscale.com/a/";
 if(strncmp(url,prefix,sizeof prefix-1)||strlen(url)>=384)return false;
 const char *path=url+sizeof prefix-1;
 return *path&&strspn(path,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")==strlen(path);
}
static bool loginBack(void){
 if(!aptMainLoop()||atomic_load(&wake))return true;
 hidScanInput();u32 k=hidKeysDown();
 if(k&KEY_TOUCH){
  touchPosition p;hidTouchRead(&p);
  if(p.px>=10&&p.px<310&&p.py>=188&&p.py<219)return true;
 }
 return k&(KEY_B|KEY_START);
}
static int networkProgress(int stage){
 if(threadGetCurrent()!=uiThread)return 1; // Data channel workers never drive the login UI.
 if(loginCancelled||loginTimeout)return 0;
 if(stage){
  progressStep=stage>=12?5:stage;networkStage=stage;stageBegan=osGetTime();lastTick=0;
  registered=access(TS_FILE,F_OK)==0;
  recordStage(stage,0);
 }
 if(loginDeadline)return 1; // keep the login QR visible during Followup
 if(loginBack()){loginCancelled=true;return 0;}
 u64 now=osGetTime();
 if(now-stageBegan>40000){loginTimeout=true;return 0;}
 if(!stage&&now-lastTick<1000)return 1;
 lastTick=now;
 const char *names[]={"",L("Сервер Tailscale","Tailscale server"),L("Защищённый канал","Secure channel"),
  L("Регистрация","Registration"),L("Устройства сети","Network devices"),L("Узлы сети","Peers"),
  L("Поиск Mac","Finding Mac"),L("Проверка TLS","Checking TLS"),L("Ответ Rex","Rex handshake"),L("Сессии","Sessions"),"","", "WireGuard","STUN","DERP"};
 snprintf(status,sizeof status,"%d/9  %s  %lus  B %s",networkStage>=12?5:networkStage,names[networkStage],(unsigned long)((now-stageBegan)/1000),L("назад","back"));
 dirty=true;draw();dirty=true;
 return 1;
}
static int browserLogin(const char *url){
 if(loginDeadline&&osGetTime()>=loginDeadline){loginTimeout=true;return 0;}
 if(loginBack()){loginCancelled=true;return 0;}
 if(!url)return 1;
 if(!*url){
  loginDeadline=0;
  strcpy(status,L("Вход подтверждён","Sign-in confirmed"));dirty=true;draw();dirty=true;
  return 1;
 }
 if(!trustedLogin(url)){loginBlocked=true;return 0;}
 if(!loginDeadline)loginDeadline=osGetTime()+180000;
 recordStage(10,0);
 u8 scratch[qrcodegen_BUFFER_LEN_FOR_VERSION(15)],qr[sizeof scratch];
 bool encoded=qrcodegen_encodeText(url,scratch,qr,qrcodegen_Ecc_MEDIUM,1,15,qrcodegen_Mask_AUTO,true);
 erase(scratch,sizeof scratch);
 if(!encoded){erase(qr,sizeof qr);loginBlocked=true;return 0;}
 gfxSet3D(false);
 u8 *t=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL),*b=bottomFrame();
 panel(t,0,0,400,240,0,CANVAS,SURFACE);
 int n=qrcodegen_getSize(qr),scale=240/(n+8),side=(n+8)*scale;
 panel(t,200-side/2,120-side/2,side,side,0,WHITE,WHITE);
 for(int y=0;y<n;y++)for(int x=0;x<n;x++)if(qrcodegen_getModule(qr,x,y))
  box(t,200-side/2+(x+4)*scale,120-side/2+(y+4)*scale,scale,scale,0);
 erase(qr,sizeof qr);
 panel(b,0,0,320,240,0,SURFACE,CANVAS);
 textUI(b,6,16,308,2,INK,L("Вход в Tailscale","Tailscale sign-in"),true);
 textUI(b,6,57,308,0,SUB,L("Сканируйте код камерой телефона","Scan the code with your phone"),true);
 textUI(b,6,80,308,0,TEAL,"login.tailscale.com",true);
 textUI(b,6,106,308,0,INK,L("Подтвердите вход для rex3ds","Approve rex3ds"),true);
 textUI(b,6,130,308,0,SUB,L("Выберите сеть вашего Mac","Choose the same network as your Mac"),true);
 textUI(b,6,157,308,0,TEAL,L("Ожидание подтверждения...","Waiting for approval..."),true);
 button(b,10,188,300,'B',L("Назад","Back"),false);
 gfxFlushBuffers();gfxSwapBuffers();gspWaitForVBlank();dirty=true;
 return 1;
}
static int keyMenu(void){
 u8 *b=bottomFrame();
 panel(b,0,0,320,240,0,SURFACE,CANVAS);
 textUI(b,5,20,310,1,INK,L("Ключ Tailscale","Tailscale key"),true);
 textUI(b,5,52,310,0,SUB,L("Запасной способ входа","Alternative sign-in"),true);
 button(b,10,92,300,'L',L("Сканировать QR ключа","Scan key QR"),true);
 button(b,10,140,300,'X',L("Ввести ключ","Enter key"),false);
 button(b,10,188,300,'B',L("Назад","Back"),false);
 gfxFlushBuffers();gfxScreenSwapBuffers(GFX_BOTTOM,false);gspWaitForVBlank1();dirty=true;
 while(aptMainLoop()){
  hidScanInput();u32 k=hidKeysDown();
  if(k&KEY_TOUCH){
   touchPosition p;hidTouchRead(&p);
   if(p.py>=92&&p.py<123)k|=KEY_L;
   if(p.py>=140&&p.py<171)k|=KEY_X;
   if(p.py>=188&&p.py<219)k|=KEY_B;
  }
  if(k&(KEY_B|KEY_START))break;
  if(k&(KEY_L|KEY_A))return 1;
  if(k&KEY_X)return 2;
  gspWaitForVBlank();
 }
 return 0;
}
