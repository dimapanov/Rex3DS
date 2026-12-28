#pragma once
#define ALL_SETTINGS
enum { GENERAL,INTERFACE,THEMES,TERMINAL,SHORTCUTS,ALERTS,SERVER,DEBUG };
static const int options[]={2,4,5,4,3,4,2,2};
static char searchTerm[80];
static int hits[32],hitCount,hitIndex;
static const char *category(int i){
 const char*names[]={L("Основные","General"),L("Интерфейс","Interface"),L("Темы","Themes"),L("Терминал","Terminal"),L("Кнопки","Shortcuts"),L("Уведомления","Notifications"),L("Сервер","Server"),L("Диагностика","Developer")};
 return names[i];
}
static const char *optionName(int i,int j){
 const char *titles[][4]={
 {L("Язык интерфейса","Language"),L("Клавиатуры","Keyboards")},
 {L("Оформление","Appearance"),L("Стиль","Style"),L("Цвет из темы","Tint with theme"),L("Объёмный экран","Stereoscopic 3D")},
 {L("Палитра","Palette"),"Midnight","Paper","Forest"},
 {L("Размер шрифта","Text size"),L("Курсор","Cursor"),L("Превью окон","Pane previews"),L("Контраст текста","High contrast")},
 {L("Клавиатура","Keyboard"),L("Шаг прокрутки","Scroll step"),L("Команды Pi","Pi commands")},
 {L("Звуки агентов","Agent sounds"),L("Громкость","Volume"),L("Индикатор 3DS","3DS LED"),L("Баннеры","Banners")},
 {L("Автоподключение","Auto-connect"),L("Проверять адрес QR","Review QR address")},
 {L("Журнал по Wi-Fi","Wi-Fi diagnostics"),L("Задержка Rex","Rex latency")}
 };
 return titles[i][j];
}
static void settingIcon(u8 *t,int x,int y,int i){
 const int shades[]={0x818994,0x353544,0xff784d,0x328260,0x666877,0xff553e,0x2084de,0x5384a0};
 int c=shades[i];
 panel(t,x,y,18,18,5,mix(c,WHITE,80),mix(c,0,40));
 if(i==2){int sw[]={0xff4861,0x6b62f9,0x34bfaa,0xffdb65};for(int j=0;j<4;j++)panel(t,x+3+6*(j%2),y+3+6*(j/2),6,6,-3,sw[j],sw[j]);}
 else if(i==1){panel(t,x+3,y+4,12,10,2,WHITE,WHITE);box(t,x+5,y+7,8,5,c);box(t,x+7,y+6,1,7,WHITE);}
 else if(i==3)label(t,x+2,y+3,2,1,WHITE,">_");
 else if(i==4){for(int j=0;j<4;j++){panel(t,x+3+7*(j%2),y+3+7*(j/2),5,5,-2,WHITE,WHITE);}}
 else if(i==5){panel(t,x+5,y+4,8,9,4,WHITE,WHITE);box(t,x+3,y+11,12,2,WHITE);box(t,x+8,y+14,2,1,WHITE);}
 else if(i==6){box(t,x+3,y+4,12,8,WHITE);box(t,x+4,y+5,10,6,c);box(t,x+6,y+14,6,1,WHITE);}
 else if(i==0){panel(t,x+3,y+3,12,12,-6,WHITE,WHITE);panel(t,x+5,y+5,8,8,-4,c,c);panel(t,x+7,y+7,4,4,-2,WHITE,WHITE);}
 else{for(int j=0;j<3;j++)box(t,x+3+j*5,y+10-j*3,3,5+j*3,WHITE);}
}
static const char *schemeName(int i){
 return i==0?L("Светлая","Light"):i==1?L("Тёмная","Dark"):L("Авто","Auto");
}
static void sampleTerminal(u8*t){
 int z=zoom,p=pan,m=maxpan;
 int bg=termBg();
 panel(t,147,58,234,124,8,bg,bg);

 char sizeInfo[64];
 snprintf(sizeInfo,sizeof sizeInfo,L("Шрифт  %d/%d     %d x %d","Text size  %d/%d     %d x %d"),zoom+1,ZOOM_MAX+1,cols[zoom],linesPerScreen[zoom]);
 textUI(t,154,65,220,0,termFg(),section==TERMINAL?sizeInfo:"Rex3DS  /  shell",true);
 const char*lines[]={"\033[32m~/Rex3DS\033[0m  \033[35mmain\033[0m","$ git status -sb","\033[33m M\033[0m  src/main.c","$ "};
 pan=0;terminalRegion(t,lines,4,0,157,92,214/widths[zoom],4,true);
 if(prefs.showCursor)box(t,157+2*widths[zoom],92+4*heights[zoom]-2,widths[zoom],2,termCursor());
 pan=p;maxpan=m;zoom=z;
}
static void appearanceSample(u8*t){
 for(int i=0;i<3;i++){
  int x=147+80*i;
  int ring=prefs.scheme==i?0x398dff:T(0xe4e6ed,0x33373b);
  panel(t,x,55,74,63,8,ring,ring);
  panel(t,x+2,57,70,59,7,0x185ea3,0x062c59);
  for(int j=0;j<2;j++){
   int c=i==0||(i==2&&j==0)?0xf0f1f7:0x151719;
   panel(t,x+12+21*j,73,28,29,4,c,c);
   box(t,x+15+j*21,81,18,2,mix(c,0x838b9f,180));
   box(t,x+15+j*21,86,13,2,mix(c,0x838b9f,130));
  }
  textUI(t,x,121,74,0,prefs.scheme==i?INK:SUB,schemeName(i),true);
 }
 char schedule[80];snprintf(schedule,sizeof schedule,L("Светлая с %02d:00 до %02d:00","Light from %02d:00 to %02d:00"),prefs.dayHour,prefs.nightHour);
 textUI(t,147,145,234,0,SUB,schedule,false);
 padKey(t,147,169,112,38,'A',L("Выбрать","Choose"),2);
 padKey(t,269,169,112,38,'B',L("Назад","Back"),0);
}
static void previewDetails(u8*t){
 if(section==INTERFACE){appearanceSample(t);return;}
 if(section==THEMES||section==TERMINAL){
  sampleTerminal(t);
  for(int j=0;j<8;j++){int c=ansi(j);panel(t,148+30*j,192,23,12,4,c,c);}
  return;
 }
 if(section==SHORTCUTS){
  const char*keys[]={"L","R","X","Y","A","B"};
  const char*fn[]={prefs.swapLR?L("Клавиатура","Keyboard"):L("Клавиши","Keys"),prefs.swapLR?L("Клавиши","Keys"):L("Клавиатура","Keyboard"),L("Редактор","Editor"),"Enter",L("Вставка","Paste"),L("Назад","Back")};
  for(int i=0;i<6;i++)padKey(t,147+119*(i%2),56+38*(i/2),115,33,*keys[i],fn[i],0);
  textUI(t,147,174,234,0,SUB,L("Крестовина: стрелки","D-pad: arrow keys"),false);
  textUI(t,147,194,234,0,SUB,L("START: удерживать для диктовки","Hold START to dictate"),false);return;
 }
 if(section==ALERTS){
  const int c[]={0x25bb86,0xe29b3b,0xef536e};
  const char*events[]={L("Задача завершена","Task complete"),L("Нужен ответ","Reply needed"),L("Ошибка задачи","Task error")};
  for(int i=0;i<3;i++){
   panel(t,147,56+i*39,234,34,6,T(WHITE,0x272a2e),T(WHITE,0x272a2e));
   panel(t,158,68+i*39,9,9,-4,c[i],c[i]);textUI(t,176,65+i*39,196,0,INK,events[i],false);
  }
  textUI(t,147,183,234,0,SUB,soundOn&&!audioReady?L("Звук недоступен","Audio unavailable"):L("Для открытого терминала","For the open terminal"),false);return;
 }
 if(section==SERVER){
  textUI(t,147,58,234,0,SUB,L("Адрес Rex","Rex address"),false);
  if(*address)label(t,147,80,33,4,INK,address);else textUI(t,147,80,234,1,INK,L("Не добавлен","Not added"),false);
  textUI(t,147,146,234,0,SUB,"Tailscale",false);
  textUI(t,147,167,234,0,TEAL,registered?L("Регистрация сохранена","Registration saved"):L("Первый вход с телефона","First sign-in by phone"),false);
  textUI(t,147,195,234,0,SUB,"HTTPS  /  TCP 443",false);return;
 }
 if(section==DEBUG){
  textUI(t,147,55,234,1,INK,"Rex3DS 1.7.2",false);
  textUI(t,147,84,234,0,SUB,L("Приёмник на Mac","Mac receiver"),false);
  label(t,147,108,32,1,TEAL,"Debug.command  UDP 34825");
  textUI(t,147,139,234,0,SUB,L("Файлы на карте памяти","Files on SD"),false);
  label(t,147,163,32,2,INK,"network.log\ncamera.log");return;
 }
 textUI(t,147,58,234,0,SUB,L("Пример ввода","Typing preview"),false);
 panel(t,147,82,234,57,8,T(WHITE,0x2a2d31),T(WHITE,0x2a2d31));
 textUI(t,153,99,222,1,INK,layoutIndex?"Hello, Rex!":"Привет, Rex!",true);
 for(int j=0;j<6;j++){char txt[8];letterAt(txt,j);tileButton(t,147+j*40,149,34,31,txt,j==0);}
 textUI(t,147,193,234,0,SUB,multi()?L("L  Сменить язык","L  Switch layout"):L("Одна раскладка","One layout"),false);
}
static void settingsTop(u8*t){
 wallpaper(t);panel(t,7,6,386,228,12,T(0xf8f8fa,0x15171a),T(0xf2f2f6,0x101114));
 panel(t,8,7,128,226,11,T(0xeaeaf0,0x202226),T(0xededf2,0x1b1d20));
 rexIcon(t,16,10,23,rex23);textUI(t,45,11,83,1,INK,"Rex3DS",false);
 for(int i=0;i<SECTIONS;i++){
  int y=38+i*24;
  if(i==section)panel(t,12,y,120,23,5,T(WHITE,0x35383d),T(WHITE,0x35383d));
  settingIcon(t,16,y+2,i);textUI(t,39,y+4,92,0,i==section?INK:SUB,category(i),false);
 }
 textUI(t,147,16,230,1,INK,category(section),false);
 box(t,147,44,234,1,mix(SUB,SURFACE,200));
 previewDetails(t);
 if(saveWarning)textUI(t,142,212,247,0,0xe54d56,L("Не удалось сохранить на SD","Could not save to SD"),true);
}
static int toggleValue(int i){
 switch(section){
 case INTERFACE:return i==2?prefs.tint:i==3?prefs.stereo:-1;
 case TERMINAL:return i==1?prefs.showCursor:i==2?prefs.previews:i==3?prefs.contrast:-1;
 case ALERTS:return i==0?soundOn:i==2?prefs.led:i==3?prefs.banners:-1;
 case SHORTCUTS:return i==2?prefs.enablePi:-1;
 case SERVER:return i==0?prefs.autoConnect:prefs.reviewHost;
 case DEBUG:return i==0?telemetry>=0:prefs.showPing;
 default:return -1;
 }
}
static const char *settingValue(int i){
 static char val[24];
 switch(section){
 case GENERAL:return i?(multi()?"RU + EN":abbr[layoutIndex]):namesLang[english];
 case INTERFACE:return i?prefs.glass?"Glass":"Classic":schemeName(prefs.scheme);
 case TERMINAL:snprintf(val,sizeof val,"%d x %d",cols[zoom],linesPerScreen[zoom]);return val;
 case SHORTCUTS:return i==0?prefs.swapLR?"L":"R":i==1?(prefs.stickSpeed==0?"1x":prefs.stickSpeed==1?"2x":"4x"):L("Сверху","Top screen");
 case ALERTS:snprintf(val,sizeof val,"%d%%",(prefs.volume+1)*25);return val;
 case SERVER:return *address?L("Сохранён","Saved"):L("Нет","None");
 case DEBUG:return "1.7.2";
 default:return "";
 }
}
static void settingsPanel(u8 *t,u8 *b){
 settingsTop(t);
 panel(b,0,0,320,240,0,SURFACE,CANVAS);
 padKey(b,13,13,61,29,'L',"<",0);
 padKey(b,246,13,61,29,'R',">",0);
 textUI(b,74,17,172,1,INK,category(section),true);
 if(section==THEMES){
  for(int i=0;i<PALETTES;i++){
   int y=48+i*28;
   if(i==prefFocus)panel(b,13,y,294,26,6,SELECTED,SELECTED);
   textUI(b,21,y+5,114,0,INK,i?paletteNames[i]:L("Как интерфейс","Match interface"),false);
   for(int j=0;j<5;j++){
    int c=i?colors[i][3+j]:T(0x584879,0xc0adfa);
    if(!i){int save=prefs.palette;prefs.palette=0;c=ansi(1+j);prefs.palette=save;}
    panel(b,151+j*22,y+6,17,14,4,c,c);
   }
   if(i==prefs.palette){panel(b,278,y+6,14,14,-7,TEAL,TEAL);panel(b,282,y+10,6,6,-3,SURFACE,SURFACE);}
  }
 }else{
  int n=options[section];
  for(int j=0;j<n;j++){
   int y=49+36*j;
   int shade=prefFocus==j?SELECTED:T(0xecebf1,0x24272b);
   panel(b,13,y,294,32,6,shade,shade);
   textUI(b,20,y+8,170,0,INK,optionName(section,j),false);
   if(section==TERMINAL&&j==0){
    textUI(b,157,y+6,38,1,zoom?INK:SUB,"-",true);
    textUI(b,195,y+8,72,0,INK,settingValue(j),true);
    textUI(b,267,y+6,40,1,zoom<ZOOM_MAX?INK:SUB,"+",true);
    continue;
   }
   int on=toggleValue(j);
   if(on<0)textUI(b,191,y+8,110,0,SUB,settingValue(j),true);
   else{
    panel(b,261,y+6,38,20,-10,on?0x2479e7:T(0xa6a7b3,0x66696c),on?0x2479e7:T(0xa6a7b3,0x66696c));
    panel(b,on?280:263,y+8,16,16,-8,WHITE,WHITE);
   }
  }
  if(n<4){
   const char *hint=section==DEBUG?(telemetry>=0?L("Журнал отправляется на Mac","Sending events to the Mac"):L("На Mac откройте Debug.command","Open Debug.command on your Mac")):
    section==SERVER?L("Проверка QR добавляет подтверждение","Review pauses before connecting"):
    section==SHORTCUTS?L("В Pi введите / для подсказок","Type / in Pi to see commands"):L("A  Открыть выбранный пункт","A  Open selected item");
   textUI(b,13,161,294,0,SUB,hint,true);
  }
 }
 padKey(b,13,193,143,34,'B',L("Назад","Back"),0);
 padKey(b,164,193,143,34,'X',L("Поиск","Search"),1);
}
