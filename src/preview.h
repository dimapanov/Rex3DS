#pragma once
enum { PREVIEW_TILES=4, PREVIEW_BYTES=8192 };
typedef struct {
 int first,n,total;
 char title[4][160],body[4][PREVIEW_BYTES];
 Program icons[4];
 bool ready[4],failed;
} Overview;
static Overview overview;
static void overviewScreen(u8 *t){
 char info[64];
 int all=menu==1?overview.total:count;
 int first=menu==1?0:selected/4*4;
 int n=all-first;if(n>4)n=4;
 wallpaper(t);
 panel(t,5,4,390,232,11,SURFACE,CANVAS);
 rexIcon(t,14+layer(1),10,23,rex23);
 textUI(t,44,11,245,1,INK,menu==2?sessionName:count?names[selected]:L("Сессии","Sessions"),false);
 if(all>4)snprintf(info,sizeof info,"%d-%d / %d",first+1,first+n,all);
 else snprintf(info,sizeof info,L("Всего %d","Total %d"),all);
 if(all)textUI(t,289,14,95,0,TEAL,info,true);
 if(!n||!prefs.previews){
  box(t,18,46,364,1,SELECTED);
  textUI(t,20,63,360,0,SUB,menu==1?L("Сервер Rex","Rex server"):L("Сессия","Session"),false);
  textUI(t,20,86,360,1,INK,menu==1?address:sessionName,false);
  textUI(t,20,123,360,0,SUB,menu==1?L("Терминалы","Terminals"):L("Выбранное окно","Selected pane"),false);
  textUI(t,20,145,360,1,INK,!count?status:!prefs.previews?(menu==2?names[selected]:L("Превью отключены","Previews off")):overview.failed?L("X  Повторить загрузку","X  Retry preview"):overview.n<0?L("Загружаем превью...","Loading preview..."):L("Нет терминалов","No terminals"),false);
  textUI(t,20,196,360,0,TEAL,L("SELECT  Настройки","SELECT  Settings"),false);
  return;
 }
 int keepZoom=zoom,keepPan=pan,keepMax=maxpan;
 for(int k=0;k<n;k++){
  int x=11+(k%2)*192+layer(1),y=40+(k/2)*85;
  int w=n==1?378:186,h=n<=2?164:80;
  if(n==3&&k==2)w=378;
  bool active=menu==2&&selected==first+k;
  int accent=active?T(0x7143cc,0x85bdff):T(0xccc6d7,0x45494f);
  panel(t,x,y,w,h,7,accent,accent);
  panel(t,x+2,y+2,w-4,h-4,6,termBg(),termBg());
  panel(t,x+2,y+2,w-4,19,5,active?SELECTED:T(0xece9f1,0x32373d),active?SELECTED:T(0xece9f1,0x32373d));
  bool valid=overview.first==first&&k<overview.n;
  Program icon=menu==2?rowProgram(first+k):valid?overview.icons[k]:(Program){0,0};
  drawProgram(t,x+8,y+4,false,icon,active?SELECTED:T(0xece9f1,0x32373d));
  textUI(t,x+32,y+4,w-38,0,INK,menu==2?names[first+k]:valid?overview.title[k]:"",false);
  if(!valid||!overview.ready[k]||!*overview.body[k]){
   textUI(t,x+4,y+h/2,w-8,0,SUB,!valid?"...":overview.ready[k]?L("Пусто","Empty"):L("Нет превью","Unavailable"),true);continue;
  }
  zoom=n==1?ZOOM_SAMPLE:0;pan=0;
  const char *rows[20],*p=overview.body[k];
  int lines=(h-26)/heights[zoom],used=0;
  while(*p){
   if(used==lines){memmove(rows,rows+1,(lines-1)*sizeof(*rows));used--;}
   rows[used++]=p;const char *nl=strchr(p,'\n');if(!nl)break;p=nl+1;
  }
  terminalRegion(t,rows,used,0,x+6,y+23,(w-12)/widths[zoom],lines,true);
 }
 zoom=keepZoom;pan=keepPan;maxpan=keepMax;
 textUI(t,15,213,206,0,SUB,menu==1?address:count?names[selected]:sessionName,false);
 snprintf(info,sizeof info,"%s  /  %d ms",routeName(),latency);
 textUI(t,228,213,150,0,online?TEAL:SUB,online?info:L("Нет связи","Offline"),true);
}
