#include "schedule.h"

static void openPrefs(int screen){
 prefFocus=section==THEMES?prefs.palette:0;previousView=viewMode;returnIntro=intro;viewMode=0;intro=0;
 setup=screen;editMask=enabled;pick=english;saveWarning=false;
}
static void drawSettings(u8 *t,u8 *b){
 if(setup==5){settingsTop(t);panel(b,0,0,320,240,0,SURFACE,CANVAS);scheduleScreen(b);return;}
 if(setup>=3){settingsPanel(t,b);if(setup==4){panel(b,0,0,320,240,0,SURFACE,CANVAS);searchScreen(b);}return;}
 wallpaper(t);panel(t,13+layer(-2),12,374,216,16,SURFACE,CANVAS);
 rexIcon(t,27,25,23,rex23);
 textUI(t,58,27,297,1,INK,setup==1?"Rex3DS / Language":L("Rex3DS / Клавиатура","Rex3DS / Keyboard"),false);
 textUI(t,28,63,344,2,INK,setup==1?(pick?"Welcome to Rex3DS":"Добро пожаловать"):L("Пример набора","Typing preview"),true);
 textUI(t,25,100,350,1,SUB,setup==1?(pick?"Choose your interface language":"Выберите язык интерфейса"):(editMask==3?"RU   +   EN":editMask==1?"RU":"EN"),true);
 if(setup==1)textUI(t,20,167,360,0,TEAL,pick?"You can change this later in Settings":"Язык можно изменить в настройках",true);
 else{
  if(editMask&1)textUI(t,30,138,340,1,TEAL,"й ц у к е н г ш щ з х ъ",true);
  if(editMask&2)textUI(t,30,169,340,1,TEAL,"q w e r t y u i o p [ ]",true);
 }
 if(saveWarning)textUI(t,20,199,360,0,TEAL,L("Не удалось сохранить на SD","Could not save to SD"),true);
 panel(b,0,0,320,240,0,SURFACE,CANVAS);
 if(setup==1){
  textUI(b,10,14,300,1,INK,"Язык интерфейса / Language",true);
  for(int i=0;i<2;i++){
   int y=53+56*i;
   tileButton(b,13,y,294,47,namesLang[i],pick==i);
   textUI(b,24,y+14,34,0,SUB,abbr[i],true);
   if(pick==i)panel(b,275,y+17,13,13,-6,PRIMARY,PRIMARY);
  }
  if(!setupFirst)button(b,13,197,100,'B',L("Назад","Back"),false);
  button(b,setupFirst?13:120,197,setupFirst?294:187,'A',pick?"Continue":"Продолжить",true);
 }else if(setup==2){
  textUI(b,10,9,300,1,INK,L("Выберите раскладки","Choose keyboards"),true);
  textUI(b,7,33,306,0,SUB,L("Одну или обе. L переключает язык.","Choose one or both. L switches layouts."),true);
  for(int i=0;i<2;i++){
   int y=59+i*51;bool on=(editMask&(1<<i))!=0;
   tileButton(b,12,y,296,44,namesLang[i],on);
   textUI(b,20,y+14,40,0,SUB,abbr[i],true);
   panel(b,268,y+11,22,22,6,on?PRIMARY:SUB,on?PRIMARY:SUB);
   textUI(b,268,y+13,22,0,on?ONPRIMARY:WHITE,on?"x":" ",true);
  }
  textUI(b,6,163,308,0,SUB,L("Влево для RU, вправо для EN","Left / right or tap a layout"),true);
  button(b,13,197,110,'B',L("Назад","Back"),false);
  button(b,131,197,176,'A',L("Сохранить","Save"),true);
 }
}
