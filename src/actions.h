#include "scheduleinput.h"
static void toggleDebug(void){
 if(telemetry>=0){debugOff();strcpy(status,L("Диагностика выключена","Diagnostics off"));}
 else if(debugOn())strcpy(status,L("Диагностика Wi-Fi включена","Wi-Fi diagnostics on"));
 else strcpy(status,L("Проверьте debug.cfg и Wi-Fi","Check debug.cfg and Wi-Fi"));
 dirty=true;
}
static void prefsInput(u32 k){
 int x=-1,y=-1;
 if(k&KEY_TOUCH){touchPosition t;hidTouchRead(&t);x=t.px;y=t.py;}
 if(setup==5){scheduleInput(k,x,y);return;}
 if(setup>=3){settingsInput(k,x,y);return;}
 if(setup==1){
  if((k&(KEY_UP|KEY_LEFT))||(y>=53&&y<100))pick=0;
  if((k&(KEY_DOWN|KEY_RIGHT))||(y>=109&&y<156))pick=1;
  if(((k&KEY_B)||(y>=197&&y<227&&x>=13&&x<113))&&!setupFirst){setup=3;return;}
  if((k&KEY_A)||(y>=197&&y<227&&x>=(setupFirst?13:120)&&x<307)){
   english=pick;
   if(setupFirst){setup=2;editMask=enabled;}
   else{saveWarning=!writeLocale();setup=3;strcpy(status,L("Настройки","Settings"));}
  }
  return;
 }
 if((k&KEY_LEFT)||(y>=59&&y<103))editMask=editMask==1?1:editMask^1;
 if((k&KEY_RIGHT)||(y>=110&&y<154))editMask=editMask==2?2:editMask^2;
 if((k&KEY_B)||(y>=197&&y<227&&x>=13&&x<123)){
  if(setupFirst){setup=1;pick=english;}
  else if(previousView==2){setup=0;viewMode=2;}
  else setup=3;
  return;
 }
 if((k&KEY_A)||(y>=197&&y<227&&x>=131&&x<307)){
  enabled=editMask;
  if(setupFirst)layoutIndex=english;
  if(!(enabled&(1<<layoutIndex)))layoutIndex=enabled==1?0:1;
  symbols=caps=false;saveWarning=!writeLocale();
  if(setupFirst){setupFirst=false;setup=0;intro=returnIntro;strcpy(status,L("Y  Сканировать QR из Rex","Y  Scan your Rex QR code"));}
  else if(previousView==2){viewMode=2;setup=0;}
  else setup=3;
  if(saveWarning)strcpy(status,L("Ошибка записи на SD","SD write failed"));
 }
}
