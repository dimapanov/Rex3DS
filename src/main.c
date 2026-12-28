#include <3ds.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <poll.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "font.h"

#include "protocol.h"
#include "diagnostics.h"
#include "layouts.h"
#define BG 0x101822
#define FG 0xe7eff8
#define MINT 0x65efc3
#define GRAY 0x99b3ce
#define MIC (1<<20)
static u8 packet[1040];
static char output[30000],draft[1024],status[160],address[128];
static bool online;

static int scroll;
static int terminalPage;
static int menu=1,page,total,selected,count,sessionPage;
static char (*ids)[48],(*names)[160];
static char sid[48],target[48],sessionName[160];
static void pixel(u8 *fb,int x,int y,int c,int a){
 u8 *p=fb+3*(x*240+239-y);
 for(int i=0;i<3;i++,c>>=8)p[i]=(p[i]*(255-a)+(c&255)*a)/255;
}
static void box(u8 *fb,int x,int y,int w,int h,int c){
 for(int i=x;i<x+w;i++)for(int j=y;j<y+h;j++)pixel(fb,i,j,c,255);
}
static void label(u8 *fb,int x,int y,int w,int lines,int color,const char *s){
 int col=0;
 while(*s && lines>0){
  unsigned a=(u8)*s++;
  if(a>=192){a&=a<224?31:a<240?15:7;while(((*s)&192)==128)a=(a<<6)|(*s++&63);}
  if(a==10||col==w){col=0;y+=13;lines--;if(a==10)continue;}
  if(lines<=0||y>228)break;
  int g=a>=32&&a<=126?a-32:a>=1040&&a<=1103?a-1040+95:a==1025?159:a==1105?160:31;
  for(int j=0;j<12;j++)for(int i=0;i<7;i++)pixel(fb,x+7*col+i,y+j,color,font[g][j][i]);
  col++;
 }
}
#include "ui.h"
static bool dark;
#define T(day,night) (dark?(night):(day))
#define INK T(0x191b17,0xf5f6f7)
#define SUB T(0x636160,0xb9bfc5)
#define TEAL T(0x25654c,0x87e5bf)
#define SURFACE T(0xfaf9f8,0x181a1d)
#define CANVAS T(0xf2f1ef,0x101214)
#define SELECTED focusColor()
#define PRIMARY T(0x191b17,0x93caff)
#define ONPRIMARY T(0xffffff,0x091b2b)
#define WHITE 0xffffff
static int mix(int a,int b,int n){
 int v=0;
 for(int k=0;k<24;k+=8)v|=((((a>>k)&255)*(256-n)+((b>>k)&255)*n)>>8)<<k;
 return v;
}
#include "appearance.h"
#include "corners.h"
static void panel(u8 *f,int x,int y,int w,int h,int r,int a,int b){
 // The LCD is column-major. Reuse the first column for full-width fills.
 if(!r&&w>=64&&h>0){
  u8 *start=f+3*(x*240+240-y-h);
  for(int j=0;j<h;j++){
   int c=a==b?a:mix(a,b,256*j/h);
   u8 *p=start+3*(h-1-j);
   p[0]=c;p[1]=c>>8;p[2]=c>>16;
  }
  for(int i=1;i<w;i++)memcpy(start+i*720,start,h*3);
  return;
 }
 // Negative radii are reserved for circular status lights and radio buttons.
 bool disc=r<0;
 r=disc?-r:(r*7+2)/4;
 if(r>w/2)r=w/2;
 if(r>h/2)r=h/2;
 if(r>32)r=32;
 for(int j=0;j<h;j++){
  int row=j<h-1-j?j:h-1-j;
  int c=a==b?a:mix(a,b,256*j/h),inset=0;
  if(row<r){
   const u8 *coverage=disc?circle[r][row]:squircle[r][row];
   while(inset<r&&coverage[inset]!=255){
    if(coverage[inset]){
     pixel(f,x+inset,y+j,c,coverage[inset]);
     pixel(f,x+w-1-inset,y+j,c,coverage[inset]);
    }
    inset++;
   }
  }
  for(int i=inset;i<w-inset;i++){
   u8 *p=f+3*((x+i)*240+239-y-j);
   p[0]=c;p[1]=c>>8;p[2]=c>>16;
  }
 }
}
static int glyph(const char **ptr){
 const u8 *s=(const u8*)*ptr;unsigned a=*s++;
 if(a>=192){a&=a<224?31:a<240?15:7;while(((*s)&192)==128)a=(a<<6)|(*s++&63);}
 *ptr=(const char*)s;
 static const unsigned extra[]={8230,8212,8211,171,187,183,215,8220,8221,8217};
 if(a>126)for(int i=0;i<10;i++)if(a==extra[i])return 161+i;
 return a>=32&&a<=126?a-32:a>=1040&&a<=1103?a-1040+95:a==1025?159:a==1105?160:31;
}
static void textUI(u8*f,int x,int y,int w,int size,int c,const char *s,bool center){
 const char *q=s;int width=0;
 while(*q&&*q!='\n')width+=ui[size][glyph(&q)][0];
 if(width>w&&size>0){textUI(f,x,y+2,w,size-1,c,s,center);return;}
 if(center&&width<w){x+=(w-width)/2;w=width;}
 int dots=width>w?ui[size][161][0]:0;
 int left=w;
 while(*s&&*s!='\n'){
  const u8 *g=ui[size][glyph(&s)];
  if(left<g[0]+dots){
   if(!dots||left<dots)break;
   g=ui[size][161];s="";
  }
  for(int j=0;j<24&&y+j<240;j++)for(int i=0;i<24&&i<left;i++){
   int a=g[1+j*24+i];if(a)pixel(f,x+i,y+j,c,a);
  }
  x+=g[0];left-=g[0];
 }
}
#include "keycaps.h"
#include "rex.h"
static void rexIcon(u8 *f,int x,int y,int size,const u8 *src){
 for(int j=0;j<size;j++)for(int i=0;i<size;i++,src+=4)
  if(src[3])pixel(f,x+i,y+j,(src[0]<<16)|(src[1]<<8)|src[2],src[3]);
}
#include "atlas.h"
extern const u32 atlas[];
enum { ZOOM_DEFAULT=3, ZOOM_SAMPLE=2, ZOOM_MAX=6 };
static int zoom=ZOOM_DEFAULT,toolsPage,toolFocus,actionFocus,macroFocus,letterFocus,prefFocus;
static const int widths[]={5,6,7,8,9,10,11},heights[]={10,11,13,15,16,18,21};
static const int cols[]={80,66,56,50,44,40,36},linesPerScreen[]={23,21,18,16,14,13,11};
// Preserve the four original SD codes, including on downgrade.
static const int zoomCode[]={0,4,1,5,2,6,3};
static int savedZoom(int code){
 for(int i=0;i<=ZOOM_MAX;i++)if(zoomCode[i]==code)return i;
 return ZOOM_DEFAULT;
}
_Static_assert(sizeof atlasOffsets/sizeof atlasOffsets[0]==ZOOM_MAX+1,"Missing terminal font");
static const char *keysPanel[]={
 "Esc","Tab","Shift Tab","Back","Home","End","PgUp","PgDn","Left","Up","Down","Right","Ctrl C","Ctrl D","Ctrl Z","Enter",
 "F1","F2","F3","F4","F5","F6","F7","F8","F9","F10","F11","F12","Insert","Delete","Space","Enter",
 "Ctrl A","Ctrl E","Ctrl F","Ctrl K","Ctrl L","Ctrl N","Ctrl P","Ctrl R","Ctrl S","Ctrl T","Ctrl U","Ctrl W","Ctrl X","Ctrl Y","Ctrl B","Enter"};
static const char *bindings[]={
 "escape","tab","shift+tab","backspace","home","end","pageup","pagedown","left","up","down","right","ctrl+c","ctrl+d","ctrl+z","enter",
 "f1","f2","f3","f4","f5","f6","f7","f8","f9","f10","f11","f12","insert","delete","space","enter",
 "ctrl+a","ctrl+e","ctrl+f","ctrl+k","ctrl+l","ctrl+n","ctrl+p","ctrl+r","ctrl+s","ctrl+t","ctrl+u","ctrl+w","ctrl+x","ctrl+y","ctrl+b","enter"};
static void tileButton(u8*,int,int,int,int,const char*,bool);
static void controls(u8 *b){
 char tmp[64];
 snprintf(tmp,sizeof tmp,"%d/%d   %d x %d",zoom+1,ZOOM_MAX+1,cols[zoom],linesPerScreen[zoom]);
 textUI(b,13,17,158,1,INK,tmp,false);
 padKey(b,178,13,62,29,'X',"-",0);
 padKey(b,245,13,62,29,'Y',"+",0);
 for(int i=0;i<16;i++){
  int x=13+75*(i%4),y=50+31*(i/4);
  panel(b,x,y,69,27,6,i==toolFocus?PRIMARY:T(WHITE,0x35393e),i==toolFocus?PRIMARY:T(0xe7e5e3,0x26292e));
  textUI(b,x,y+6,69,0,i==toolFocus?ONPRIMARY:INK,keysPanel[(toolsPage-1)*16+i],true);
 }
 textUI(b,13,175,294,0,SUB,online?L("L / R  вкладки     A  ввод     B  назад","L / R  tabs    A  send    B  back"):L("Нет связи","Offline"),true);
 const char *tabs[]={L("Клавиши","Keys"),"F1 - F12","Ctrl",L("Готово","Done")};
 for(int i=0;i<4;i++)tileButton(b,13+75*i,198,69,29,tabs[i],i==toolsPage-1);

}
static unsigned rune(const char **ptr){
 const u8 *p=(const u8*)*ptr;unsigned a=*p++;
 if(a>=192){a&=a<224?31:a<240?15:7;while((*p&192)==128)a=(a<<6)|(*p++&63);}
 *ptr=(const char*)p;return a;
}
static void letter(u8 *f,int x,int y,unsigned code,int fg,int bg,int style){
 int w=widths[zoom],h=heights[zoom];
 if(style&8){int temp=fg;fg=bg<0?SURFACE:bg;bg=temp;}
 if(bg>=0)box(f,x,y,w,h,bg);
 if(code==32)return;
 int lo=0,hi=GLYPHS;
 while(lo<hi){int m=(lo+hi)/2;if(atlas[m]<code)lo=m+1;else hi=m;}
 if(lo==GLYPHS||atlas[lo]!=code){
  if(code!='?')letter(f,x,y,'?',fg,bg,0);
  return;
 }
 int offset=atlasOffsets[zoom];
 const u8 *bits=(const u8*)(atlas+GLYPHS)+offset+lo*((w*h+1)/2);
 if(style&2)fg=mix(fg,bg<0?SURFACE:bg,110);
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){
  int idx=j*w+i,a=((bits[idx/2]>>((idx%2)?0:4))&15)*17;
  int dx=i+((style&16)?(h/2-j)/5:0);
  if(!a||dx<0||dx>=w)continue;
  pixel(f,x+dx,y+j,fg,a);
  if((style&1)&&dx+1<w)pixel(f,x+dx+1,y+j,fg,a/2);
 }
 if(style&4)box(f,x,y+h-1,w,1,fg);
 if(style&32)box(f,x,y+h/2,w,1,fg);
}

static int pan,maxpan;
static int ansi(int v){
 static const int pal[]={0x20201f,0xb52f45,0x17754b,0x92570c,0x3852b3,0x91388b,0x06757a,0x717173,
 0x66636e,0xd5355c,0x12805f,0xa26b12,0x5061cf,0xab42a5,0x098297,0x4a494a};
 if(v<0||v>255)return INK;
 static const int night[]={0x707477,0xff8598,0x85e2b3,0xffcf84,0x96baff,0xe39cfc,0x83dcf5,0xe6e8ed,
 0xa59ead,0xff9aab,0xabffcb,0xffdf9a,0xb7ccff,0xf3b5ff,0xaaeeff,0xffffff};
 if(prefs.palette&&v<16)return v<8?colors[prefs.palette][v+3]:mix(colors[prefs.palette][v-5],termFg(),82);
 if(v<16)return dark?night[v]:pal[v];
 if(v>=232)return (8+10*(v-232))*0x10101;
 int scale[]={0,95,135,175,215,255};v-=16;
 return (scale[v/36]<<16)|(scale[v/6%6]<<8)|scale[v%6];
}
static int caretRow=-1,caretCol=-1;
static int viewMode;
static char filter[145],macros[4][1024]={"git status","git diff","pwd","ls -la"};
static bool caps,direct;

static void tileButton(u8 *b,int x,int y,int w,int h,const char *label,bool active){
 int c=active?SELECTED:T(0xe9e6eb,0x303337);
 panel(b,x,y,w,h,7,c,c);textUI(b,x+1,y+(h-16)/2,w-2,0,INK,label,true);
}
static void letterAt(char *out,int n){
 if(symbols&&n>=42){strcpy(out,n==42?"&&":"||");return;}
 const char *s=layout[symbols?4:layoutIndex*2+caps];
 for(int i=0;i<n&&*s;i++)rune(&s);
 const char *p=s;if(*s)rune(&s);
 memcpy(out,p,s-p);out[s-p]=0;
}
static void extraScreen(u8 *b){
 panel(b,0,0,320,240,0,SURFACE,CANVAS);
 if(viewMode==1){
  textUI(b,13,13,294,1,INK,L("Сессии","Sessions"),false);
  const char *opts[]={L("Поиск","Search"),L("Сбросить поиск","Clear search"),L("Создать","New session"),L("Переименовать","Rename"),L("Избранное","Toggle favourite"),L("Закрыть сессию","Close session")};
  for(int i=0;i<6;i++)tileButton(b,13+151*(i%2),42+42*(i/2),143,34,opts[i],i==actionFocus);
  textUI(b,13,168,294,0,SUB,count?names[selected]:L("Нет выбранной сессии","No session selected"),true);
  button(b,13,197,294,'B',L("Назад","Back"),false);
 }else if(viewMode==2){
  textUI(b,13,13,175,0,direct?TEAL:SUB,direct?L("Прямой ввод","Direct input"):L("Черновик","Draft"),false);
  tileButton(b,196,10,111,24,L("Раскладки","Layouts"),false);
  if(!direct){
   size_t start=strlen(draft),nc=0;while(start&&nc<41){start--;if((draft[start]&192)!=128)nc++;}
   label(b,13,36,41,1,INK,draft+start);
  }else textUI(b,13,34,294,0,TEAL,L("Символы сразу уходят в Rex","Keystrokes go straight to Rex"),false);
  int columns=symbols?11:12,kh=symbols?25:33;
  for(int i=0;i<(symbols?44:36);i++){
   char v[8];letterAt(v,i);
   int x=13+(i%columns)*297/columns,y=55+i/columns*kh;
   int w=13+(i%columns+1)*297/columns-x-3;
   bool focused=i==letterFocus;
   panel(b,x,y,w,kh-3,5,focused?PRIMARY:T(WHITE,0x34373a),focused?PRIMARY:T(0xe4e4e6,0x2a2c30));
   textUI(b,x,y+(kh-19)/2,w,0,focused?ONPRIMARY:INK,v,true);
  }
  if(symbols)tileButton(b,13,157,88,30,"ABC",true);
  else{tileButton(b,13,157,44,30,"Shift",caps);tileButton(b,60,157,41,30,"123",false);}
  if(multi())tileButton(b,104,157,44,30,abbr[layoutIndex],true);
  tileButton(b,multi()?151:104,157,multi()?91:138,30,L("Y  Пробел","Y  Space"),false);
  tileButton(b,245,157,62,30,"X  <--",false);
  tileButton(b,13,192,103,35,direct?L("В черновик","Draft"):L("Прямой ввод","Direct input"),direct);
  tileButton(b,121,192,105,35,direct?"Enter":L("Макросы","Macros"),false);
  tileButton(b,231,192,76,35,L("B Назад","B Back"),true);
 }else if(viewMode==3){
  textUI(b,13,13,294,1,INK,L("Быстрые команды","Quick commands"),false);
  for(int i=0;i<4;i++){
   tileButton(b,13,42+37*i,207,32,macros[i],i==macroFocus);
   tileButton(b,225,42+37*i,82,32,L("Изменить","Edit"),false);
  }
  textUI(b,5,192,310,0,SUB,L("A  В черновик      X  Изменить","A  Add to draft      X  Edit"),true);
  textUI(b,5,215,310,0,INK,L("B   Назад","B   Back"),true);
 }
}

static void terminalRegion(u8*f,const char **rows,int n,int first,int xbase,int ybase,int columns,int limit,bool miniature){
 int fg=termFg(),bg=-1,style=0,w=widths[zoom],h=heights[zoom];maxpan=0;
 for(int row=0;row<n;row++){
  const char *s=rows[row];int col=0,y=ybase+(row-first)*h;
  while(*s&&*s!='\n'){
   if(*s==27&&s[1]=='['){
    int args[32]={0},j=0;s+=2;
    while((*s>='0'&&*s<='9')||*s==';'){
     if(*s==';'){if(j<31)j++;}
     else if(args[j]<10000)args[j]=args[j]*10+*s-'0';
     s++;
    }
    if(*s!='m')continue;
    s++;
    for(int k=0;k<=j;k++){
     int a=args[k];
     if(!a){fg=termFg();bg=-1;style=0;}
     else if(a==1)style|=1;
     else if(a==2)style|=2;
     else if(a==3)style|=16;
     else if(a==4)style|=4;
     else if(a==7)style|=8;
     else if(a==9)style|=32;
     else if(a==22)style&=~3;
     else if(a==23)style&=~16;
     else if(a==24)style&=~4;
     else if(a==27)style&=~8;
     else if(a==29)style&=~32;
     else if(a==39)fg=termFg();
     else if(a==49)bg=-1;
     else if(a>=30&&a<=37)fg=ansi(a-30);
     else if(a>=90&&a<=97)fg=ansi(a-82);
     else if(a>=40&&a<=47)bg=ansi(a-40);
     else if(a>=100&&a<=107)bg=ansi(a-92);
     else if((a==38||a==48)&&k+2<=j){
      int value=INK;
      if(args[k+1]==5){value=ansi(args[k+2]);k+=2;}
      else if(args[k+1]==2&&k+4<=j){value=((args[k+2]&255)<<16)|((args[k+3]&255)<<8)|(args[k+4]&255);k+=4;}
      if(a==38)fg=value;else bg=value;
     }
    }
    continue;
   }
   unsigned cp=rune(&s);
   if(cp==0xfe0f||cp==0x200d)continue;
   int x=xbase+(col-pan)*w;
   col++;
   if(x<xbase||x+w>xbase+w*columns||row<first||row>=first+limit)continue;
   int color=fg;
   if(bg<0){
    int paper=termBg();
    int lum=(fg>>16)*3+(fg>>8&255)*6+(fg&255);
    int base=(paper>>16)*3+(paper>>8&255)*6+(paper&255);
    if(abs(lum-base)<(prefs.contrast?1050:650))color=mix(fg,termFg(),prefs.contrast?169:120);
   }
   letter(f,x,y,cp,color,bg,style);
  }
  if(prefs.showCursor&&!miniature&&row==caretRow&&caretCol>=pan&&caretCol<pan+columns&&row>=first&&row<first+linesPerScreen[zoom])
   box(f,(400-w*columns)/2+(caretCol-pan)*w,y+h-2,w,2,termCursor());
  if(col-columns>maxpan)maxpan=col-columns;
 }
}
static int latency,replyMs=-1;
static u64 replyTime;
static void recordReply(int ms,u64 now){
 if(ms<0){replyMs=-1;replyTime=0;return;}
 replyMs=replyMs<0?ms:(3*replyMs+ms+2)/4;
 replyTime=now;
}
u32 __stacksize__=256*1024;
static int intro;
static bool oldTheme,firstVisit,themeFromPrefs;
// Positive depth moves the left-eye image right, putting the layer in front.
static int eye,tiltX,tiltY,slide,depth;
static bool gyro;
static u64 slideStart,toastEnd;
static int direction;
static char toast[96];

static int clampInt(int n,int bound){return n>bound?bound:n< -bound?-bound:n;}
static int layer(int n){
 int v=(depth*(n<0?-n:n)+50)/100;
 return eye*(n<0?-v:v);
}
static void notifyUser(const char *msg){
 snprintf(toast,sizeof toast,"%s",msg);
 toastEnd=osGetTime()+1500;
}
static void floatingIcon(u8 *t,int y){
 int x=158+layer(3)+tiltX;
 int shadow=T(0xd7ccdd,0x08090a);
 panel(t,161+layer(-1),y+5,78,79,16,shadow,mix(shadow,CANVAS,115));
 rexIcon(t,x,y+tiltY,84,rex84);
}
static void overlay(u8 *t){
 if(toastEnd&&prefs.banners){
  int x=164+layer(2);
  panel(t,x,223,230,17,7,PRIMARY,PRIMARY);
  textUI(t,x+6,224,218,0,ONPRIMARY,toast,true);
 }
}

static void wallpaper(u8 *t){
 for(int x=0;x<400;x++){
  int u=128+clampInt((x+layer(-3)-tiltX*2)*256/400-128,128);
  int a=mix(T(0x9898f9,0x303337),T(0xf0bbf7,0x494d51),u);
  int b=mix(T(0xcfb6f4,0x292c30),T(0xff9365,0x45494c),u);
  panel(t,x,0,1,240,0,a,b);
 }
}
static void choice(u8 *b,int x,bool night){
 bool active=night==dark;
 int base=night?0x121416:0xffffff;
 int edge=active?T(0x7541d0,0x85bdff):T(0xc9c6d0,0x484c50);
 panel(b,x,43,143,96,11,edge,edge);
 panel(b,x+2,45,139,92,9,base,base);
 for(int i=0;i<131;i++)panel(b,x+6+i,49,1,52,0,
  mix(night?0x42474b:0xb7adfb,night?0x383e44:0xf4c6e8,i*256/131),
  mix(night?0x1b2024:0xc2b3f5,night?0x242729:0xff946b,i*256/131));
 panel(b,x+19,57,105,44,5,night?0x32363a:0xf1eff5,base);
 panel(b,x+19,69,105,32,0,base,base);

 label(b,x+26,74,13,1,night?0x84e7be:0x147456,"$ echo Rex");
 label(b,x+26,86,13,1,night?0xfefbff:0x302937,"Rex");
 textUI(b,x+12,109,91,1,night?0xffffff:0x121416,night?L("Тёмная","Dark"):L("Светлая","Light"),false);
 panel(b,x+112,110,17,17,-8,edge,edge);
 panel(b,x+114,112,13,13,-6,base,base);
 if(active)panel(b,x+117,115,7,7,-3,edge,edge);
}
static void welcome(u8 *t,u8 *b){
 wallpaper(t);
 if(intro==1){
  panel(t,23+layer(-2)-tiltX,17-tiltY,354,206,16,SURFACE,CANVAS);
  floatingIcon(t,39);
  textUI(t,28,139,344,2,INK,L("Добро пожаловать в Rex3DS","Welcome to Rex3DS"),true);
  textUI(t,28,173,344,1,SUB,L("Ваш терминал Rex на Nintendo 3DS","Your Rex terminal on Nintendo 3DS"),true);
  textUI(b,16,12,290,2,INK,L("Как это работает","Getting started"),false);
  const char *titles[]={L("Добавьте Rex","Add Rex"),L("Подключите Tailscale","Connect Tailscale"),L("Откройте сессию","Open a session")};
  const char *notes[]={L("Сканируйте QR из Pair with This Mac.","Scan the code in Pair with This Mac."),L("Подтвердите вход с телефона.","Approve on your phone."),L("A вставляет текст, Y нажимает Enter.","Paste with A and press Y for Enter.")};
  for(int i=0;i<3;i++){
   int y=50+45*i;char num[2]={'1'+i,0};
   panel(b,16,y+3,26,26,13,SELECTED,SELECTED);
   textUI(b,16,y+6,26,1,INK,num,true);
   textUI(b,53,y-3,260,1,INK,titles[i],false);
   textUI(b,53,y+17,260,0,SUB,notes[i],false);
  }
  button(b,16,195,106,'B',L("Назад","Back"),false);
  button(b,128,195,176,'A',L("Выбрать тему","Choose theme"),true);
 }else{
  panel(t,19+layer(-3)-tiltX,24,362,193,12,T(0xb289ad,0x101114),T(0xb37877,0x141518));
  panel(t,19+layer(-1),21,362,192,12,SURFACE,SURFACE);
  panel(t,19+layer(-1),21,362,34,12,T(0xf7f4f8,0x2d3034),T(0xede8f0,0x272a2e));
  panel(t,19+layer(-1),42,362,13,0,T(0xf1ecf3,0x26292e),T(0xede8f0,0x272a2e));

  rexIcon(t,132+layer(2),27,23,rex23);
  textUI(t,162,28,194,1,INK,"Rex3DS / shell",false);
  const char *demo[]={"\033[32m ~/Rex3DS   main\033[0m","","$ git status --short",
   " \033[33mM\033[0m src/main.c"," \033[32mA\033[0m theme.bin","",L("\033[35m$\033[0m echo 'Привет, Rex!'","\033[35m$\033[0m echo 'Hello, Rex!'"),L("Привет, Rex!","Hello, Rex!"),"", "$ "};
  for(int j=0;j<10;j++){
   const char *s=demo[j];int x=36,c=INK;
   while(*s){
    if(*s==27){s+=2;if(*s=='0'){c=INK;s+=2;}else{c=ansi(s[1]-'0');s+=3;}continue;}
    int prev=zoom;zoom=ZOOM_SAMPLE;letter(t,x,68+j*13,rune(&s),c,-1,0);zoom=prev;x+=7;
   }
  }
  box(t,50,186,7,11,INK);
  textUI(b,8,8,304,2,INK,L("Оформление","Appearance"),true);
  choice(b,12,false);choice(b,165,true);
  textUI(b,4,150,312,0,SUB,L("Изменить тему можно на экране серверов.","Change the theme in Settings anytime."),true);
  button(b,12,193,111,'B',firstVisit?L("Назад","Back"):L("Отмена","Cancel"),false);
  button(b,131,193,177,'A',firstVisit?L("Продолжить","Continue"):L("Сохранить","Save"),true);
 }
}

#include "alerts.h"
#include "dashboard.h"
#include "preferences.h"
#include "search.h"
#include "settings.h"
static void connectionScreen(u8*t,u8*b){
 serverTop(t);
 textUI(b,13,16,146,1,INK,"Rex3DS",false);
 settingsLink(b,170,15);
 box(b,13,49,294,1,mix(SURFACE,SUB,48));
 if(progressStep){
  textUI(b,13,76,294,1,INK,L("Подключаемся...","Connecting..."),true);
  panel(b,32,115,256,5,2,SELECTED,SELECTED);
  panel(b,32,115,256*progressStep/9,5,2,TEAL,TEAL);
  textUI(b,13,139,294,0,SUB,L("Не закрывайте консоль","Keep the console open"),true);
  padKey(b,13,185,294,42,'B',L("Отмена","Cancel"),0);
  return;
 }
 if(*address){
  char name[128];snprintf(name,sizeof name,"%.*s",(int)strcspn(address,"."),address);
  textUI(b,13,67,294,0,SUB,L("Выбранный сервер","Selected server"),false);
  textUI(b,13,88,294,2,INK,name,false);
  textUI(b,13,119,294,0,SUB,L("X  Изменить адрес","X  Edit address"),false);
  textUI(b,13,147,294,0,TEAL,L("L  Вход по ключу","L  Use auth key"),false);
  padKey(b,13,185,115,42,'Y',L("Сменить","Change"),0);
  padKey(b,136,185,171,42,'A',registered?L("Подключиться","Connect"):L("Войти","Sign in"),2);
 }else{
  textUI(b,13,74,294,2,INK,L("Добавьте сервер","Add a server"),false);
  textUI(b,13,110,294,0,SUB,L("Сканируйте код Rex с экрана Mac","Scan the Rex code on your Mac"),false);
  textUI(b,13,131,294,0,SUB,L("или введите адрес в сети Tailscale.","or enter its Tailscale address."),false);
  padKey(b,13,185,130,42,'X',L("Ввести адрес","Enter host"),0);
  padKey(b,151,185,156,42,'Y',L("Сканировать QR","Scan QR"),2);
 }
}

static bool dirty=true;
#include "program.h"
#include "preview.h"
static bool padHelp;
#include "pimenu.h"
#include "pad.h"
static void scene(u8 *t,u8 *b){
 if(!viewMode)panel(b,0,0,320,240,0,SURFACE,CANVAS);
 if(intro){welcome(t,b);}
 else if(menu==3){connectionScreen(t,b);}
 else if(menu){
  overviewScreen(t);if(!viewMode)drawList(b);
 }else{
  panel(t,0,0,400,240,0,termBg(),termBg());
  const char *rows[110],*p=strchr(output,'\n');int n=0;
  while(p&&n<110){rows[n++]=++p;p=strchr(p,'\n');}
  int lines=linesPerScreen[zoom];
  if(scroll>n-lines)scroll=n-lines;
  if(scroll<0)scroll=0;
  terminalRegion(t,rows,n,n>lines?n-lines-scroll:0,(400-widths[zoom]*cols[zoom])/2,(240-lines*heights[zoom])/2,cols[zoom],lines,false);
  if(viewMode)return;
  if(toolsPage){controls(b);return;}
  if(piVisible()){drawPi(b);return;}
  terminalPad(b);
 }
}
// VBlank0 only synchronizes the top LCD. Never draw into the previous
// bottom front buffer until GSP has processed the bottom swap.
static u8 *bottomFrame(void){
 while(gspIsPresentPending(GSP_SCREEN_BOTTOM)&&!aptShouldJumpToHome()&&!aptShouldClose())gspWaitForVBlank1();
 return gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
}
static void draw(void){
 static u64 lastMotion;
 static float tx,ty;
 u64 now=osGetTime();
 float slider=prefs.stereo?osGet3DSliderState():0;
 int d=(slider>0&&slider<=1)?(int)(slider*100+0.5f):0;
 if(d!=depth){dirty=true;depth=d;}
 bool stereo=depth>0;
 if(stereo!=gfxIs3D()){gfxSet3D(stereo);dirty=true;}
 bool motion=stereo&&(menu||intro);
 if(motion!=gyro){
  if(motion)gyro=R_SUCCEEDED(HIDUSER_EnableGyroscope());
  else{HIDUSER_DisableGyroscope();gyro=false;}
 }
 if(deleteFlash&&now>=deleteFlash){deleteFlash=0;dirty=true;}
 if(toastEnd&&now>=toastEnd){toastEnd=0;dirty=true;}
 if(now-lastMotion>=32||!motion){
  lastMotion=now;
  int dx=0,dy=0;
  if(gyro){
   angularRate rate={0};hidGyroRead(&rate);
   tx=tx*0.83f+clampInt(rate.z,1600)*0.0012f;
   ty=ty*0.83f+clampInt(rate.y,1600)*0.0009f;
   dx=clampInt((int)(tx*depth/100),4);dy=clampInt((int)(ty*depth/100),3);
  }else tx=ty=0;
  if(dx!=tiltX||dy!=tiltY){tiltX=dx;tiltY=dy;dirty=true;}
 }
 int step=0;
 if(stereo&&direction&&now-slideStart<180){
  int rem=180-(int)(now-slideStart);
  step=direction*rem*rem/1350;
 }else direction=0;
 if(step!=slide){slide=step;dirty=true;}
 if(!dirty){gspWaitForVBlank();return;}
 dirty=false;
#ifdef __3DS__
 u64 frameStart=telemetry>=0?svcGetSystemTick():0;
#endif
 u8 *b=bottomFrame();
 u8 *left=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
 eye=stereo?1:0;
 if(setup)drawSettings(left,b);else scene(left,b);
 if(stereo){
  u8 *right=gfxGetFramebuffer(GFX_TOP,GFX_RIGHT,NULL,NULL);
  eye=-1;
  if(setup)drawSettings(right,b);else if(!intro&&(menu==1||menu==2))overviewScreen(right);
  else if(menu||intro)scene(right,b);
  else memcpy(right,left,400*240*3);
  if(menu!=3&&!intro&&!setup)overlay(right);
  eye=1;
 }
 if(menu!=3&&!intro&&!setup)overlay(left);
 eye=0;
 if(viewMode&&!setup)extraScreen(b);
 gfxFlushBuffers();gfxSwapBuffers();
#ifdef __3DS__
 if(frameStart){
  u32 us=(svcGetSystemTick()-frameStart)*1000000ULL/SYSCLOCK_ARM11;
  perfFrames++;perfTotal+=us;if(us>perfMax)perfMax=us;
 }
#endif
 gspWaitForVBlank();
}

#include <stdatomic.h>
#include <3ds/services/mcuhwc.h>
#define DIR "sdmc:/3ds/Rex3DS/"
static LightLock frames,wire;
static Thread reader,sender;
static LightEvent refreshEvent;
static atomic_bool typing;
static atomic_bool halt,wake,jobDone,previewCancel;
static aptHookCookie hook;
static bool ledReady,jobOK,jobDirect,fresh;
static char incoming[30000],jobOp,panelTitle[160];
static int jobLen,linkEvent,agentEvent,frameMs;
static char favorite[32][48];
// The keyboard is a library applet. Returning from it is not a wake from sleep.
static atomic_bool inKeyboard;
static void lifecycle(APT_HookType event,void *user){
 if(inKeyboard&&(event==APTHOOK_ONSUSPEND||event==APTHOOK_ONRESTORE))return;
 if(event==APTHOOK_ONSUSPEND||event==APTHOOK_ONSLEEP){soundStop();previewCancel=true;halt=true;}
 if(event==APTHOOK_ONWAKEUP||event==APTHOOK_ONRESTORE)wake=true;
}
static void keyboardPoll(void *unused){
 while(inKeyboard&&!wake){
  if(!LightLock_TryLock(&wire)){
   if(node)ts3ds_poll(node);
   LightLock_Unlock(&wire);
  }
  svcSleepThread(30000000LL);
 }
}
static char attached[48];
static void waitWorker(Thread worker){
 while(threadJoin(worker,20000000ULL)!=0){
  if(aptShouldJumpToHome()&&!aptShouldClose())aptHandleJumpToHome();
 }
}
static void stopOverview(void);
static void clearRows(void);
static void profiles(bool start){
 stopOverview();clearRows();
 padHelp=false;closeRex();online=false;menu=3;dirty=true;attached[0]=0;
 registered=access(TS_FILE,F_OK)==0;
 if(start){
  FILE *f=fopen(DIR "server.txt","r");
  if(f){char line[152]={0};if(fgets(line,sizeof line,f)){line[strcspn(line,"\r\n")]=0;if(!parseHost(line,address))address[0]=0;}fclose(f);}
  f=fopen(DIR "stars.bin","rb");if(f){fread(favorite,1,sizeof favorite,f);fclose(f);}
  for(int i=0;i<32;i++)favorite[i][47]=0;
 }
 strcpy(status,*address?L("Проверьте адрес сервера","Check the server address"):L("Y  Сканировать QR из Rex","Y  Scan your Rex QR code"));
}
static bool attachRex(const char *id){
 if(!strcmp(id,attached))return true;
 if(*attached){succeeded(rpc("session.detach",sessionArg(attached)));attached[0]=0;}
 if(!succeeded(rpc("session.attach",sessionArg(id))))return false;
 strcpy(attached,id);return true;
}
static int starIndex(const char *id){
 for(int i=0;i<32;i++)if(!strcmp(favorite[i],id))return i;
 return -1;
}
#include "program_status.h"
#include "fetch.h"
#include "rows.h"
static void loadMenu(int level,int number){
 stopOverview();clearRows();dirty=true;menu=level;sessionPage=level==1?number:sessionPage;
 online=listRows(level,number);traceEvent("LIST",!online,level,total);
 strcpy(status,online?(count?L("Готово","Done"):L("Список пуст","No items")):L("Нет ответа Rex. X для повтора","No reply. Press X to retry"));
}
static bool request(char op,const void *body,u32 len){
 const char *v=body;
 if(op=='F'){
  int k=starIndex(v);
  if(k>=0)favorite[k][0]=0;
  else for(int i=0;i<32;i++)if(!*favorite[i]){strcpy(favorite[i],v);break;}
  FILE *f=fopen(DIR "stars.bin","wb");if(f){fwrite(favorite,1,sizeof favorite,f);fclose(f);}
 }else{
  if(!validId(ids[selected],"session:")||!attachRex(ids[selected]))return false;
  J *args=sessionArg(ids[selected]);
  if(op=='J')strval(args,"label",v);
  if(!succeeded(rpc(op=='J'?"session.set_label":"session.destroy",args)))return false;
  if(op=='Z')attached[0]=0;
 }
 loadMenu(1,0);return online;
}
#include "scanner.h"
static bool importQR(struct quirc_data *d,bool server,char *out){
 if(d->payload_len<1||d->payload_len>140)return false;
 d->payload[d->payload_len]=0;
 char *v=(char*)d->payload;
 if(strlen(v)!=(size_t)d->payload_len)return false;
 if(server)return !strncmp(v,"https://",8)&&parseHost(v,out);
 if(d->payload_len<20||d->payload_len>=128||strncmp(v,"tskey-auth-",11)||strpbrk(v," \r\n\t"))return false;
 strcpy(out,v);return true;
}
#include "camera.h"
#include "photo.h"
static bool keyboardText(SwkbdState *kb,char *out,size_t cap){
 inKeyboard=true;
 Thread poller=(menu!=3&&online&&!reader)?threadCreate(keyboardPoll,NULL,131072,0x32,-2,false):NULL;
 bool ok=swkbdInputText(kb,out,cap)==SWKBD_BUTTON_CONFIRM;
 inKeyboard=false;
 if(poller){waitWorker(poller);threadFree(poller);}
 dirty=true;
 return ok&&!wake&&!aptShouldClose();
}
static bool inputAuth(char *key){
 static SwkbdState kb;
 swkbdInit(&kb,SWKBD_TYPE_NORMAL,2,127);
 swkbdSetPasswordMode(&kb,SWKBD_PASSWORD_HIDE_DELAY);
 swkbdSetHintText(&kb,"tskey-auth-...");
 bool ok=keyboardText(&kb,key,128);
 if(!ok||strncmp(key,"tskey-auth-",11)||strlen(key)<20||strpbrk(key," \r\n\t")){
  erase(key,128);strcpy(status,ok?L("Нужен ключ tskey-auth-...","Expected tskey-auth-..."):L("Регистрация отменена","Registration cancelled"));return false;
 }
 return true;
}
#include "login.h"
static void connecting(bool manual){
 if(!*address){strcpy(status,L("Сначала добавьте сервер кнопкой Y","Add a server with Y first"));return;}
 char key[128]={0};
 while(manual){
  int choice=keyMenu();
  if(!choice)return;
  if(choice==1?scanQR(key,false):inputAuth(key))break;
  erase(key,sizeof key);
 }
 closeRex();
 networkStage=0;loginDeadline=0;loginCancelled=loginTimeout=loginBlocked=false;
 strcpy(status,L("Подключаюсь к Tailscale...","Connecting to Tailscale..."));dirty=true;draw();dirty=true;
 int rc=startNode(manual?key:NULL);erase(key,sizeof key);
 registered=access(TS_FILE,F_OK)==0;traceEvent("TAILNET",rc,registered,0);
 if(rc){
  recordStage(networkStage,rc);
  strcpy(status,loginCancelled?L("Вход отменён","Sign-in cancelled"):
   loginTimeout?L("Время вышло. A для повтора","Timed out. Press A to retry"):
   loginBlocked?L("Ссылка отклонена. L для ключа","Link rejected. L for key"):
   rc==TS3DS_ERR_IO?L("Проверьте запись на SD","Check SD card"):
   L("Ошибка Tailscale. A повтор, L ключ","Tailscale error. A retry, L key"));
  if(!loginCancelled&&!loginBlocked&&!loginTimeout&&rc!=TS3DS_ERR_IO)
   snprintf(status,sizeof status,L("Этап %d  код %d  A повтор, L ключ","Stage %d  code %d  A retry, L key"),networkStage,rc);
  dirty=true;draw();return;
 }
 strcpy(status,L("Подключаюсь к серверу Rex...","Connecting to Rex..."));dirty=true;draw();dirty=true;
 u64 began=osGetTime();rc=rexConnect(address);traceEvent("REX",rc,0,0);latency=(int)(osGetTime()-began);
 if(rc){
  recordStage(networkStage,rc);closeRex();strcpy(status,loginCancelled?L("Отменено","Cancelled"):rc==-1?L("Узел недоступен. Проверьте Tailscale","Host unavailable. Check Tailscale"):rc==-2?L("Ошибка TLS. Проверьте дату и адрес","TLS error. Check date and host"):rc==-3?L("Сервер не открыл WebSocket","Server did not open a WebSocket"):L("Несовместимая версия Rex","Unsupported Rex version"));return;
 }
 if(!networkProgress(9)){profiles(false);return;}
 FILE *f=fopen(DIR "server.txt","w");if(f){fputs(address,f);fclose(f);}
 filter[0]=0;attached[0]=0;loadMenu(1,0);recordStage(online?11:9,online?0:-1);
}
static void connectRex(bool manual){
 progressStep=0;connecting(manual);progressStep=0;dirty=true;
}
static Program watcherProgram;
static bool watcherFresh;
static unsigned pollDelay(unsigned unchanged,bool input){
 if(input)return 90;
 if(unchanged<6)return 300;
 return unchanged<12?650:1500;
}
static void readLoop(void *unused){
 static char result[30001];int last=-1;unsigned unchanged=0;
 bool initial=true;
 u64 check=0;
 while(!halt){
  LightLock_Lock(&wire);
  if(halt){LightLock_Unlock(&wire);break;}
  bool input=atomic_exchange(&typing,false);
  u64 started=svcGetSystemTick();
  bool ok=snapshot(sid,target,result,sizeof result);
  u64 elapsed=(svcGetSystemTick()-started)*1000/SYSCLOCK_ARM11;
  if(ok){
   int row=-1,col=-1;
   size_t n=strlen(result);
   for(size_t i=0;i<n;i++)if(result[i]=='\r')result[i]=' ';
   while(n&&(result[n-1]=='\n'||result[n-1]=='\r'))result[--n]=0;
   char *esc=strrchr(result,27);
   if(esc&&n&&result[n-1]=='H'&&sscanf(esc,"\033[%6d;%6dH",&row,&col)==2){*esc=0;n=esc-result;row--;col--;}
   char *start=result+n;int lines=0;
   while(start>result&&result+n-start<29000){
    if(start[-1]=='\n'&&++lines>=100)break;
    start--;
   }
   if(start!=result||row>99||col>30000||row<0||col<0)row=col=-1;
   char header[192];
   int hn=snprintf(header,sizeof header,"T%d %d\n%.150s\n",row,col,panelTitle);
   LightLock_Lock(&frames);
   bool changed=initial||strncmp(incoming,header,hn)||strcmp(incoming+hn,start);
   if(changed){
    memcpy(incoming,header,hn);strcpy(incoming+hn,start);
   }
   if(changed||input)fresh=true;
   initial=false;
   unchanged=changed||input?0:unchanged<20?unchanged+1:20;
   frameMs=elapsed>9999?9999:(int)elapsed;linkEvent=1;
   LightLock_Unlock(&frames);
  }

  if(ok&&!halt&&!typing&&osGetTime()>check){
   check=osGetTime()+3500;
   J *obj=blockMethod(sid,target,"program_status",NULL);
   if(obj){
    LightLock_Lock(&frames);watcherProgram=readProgram(obj);watcherFresh=true;LightLock_Unlock(&frames);
    J *list=json_object_object_get(obj,"records");
    if(list&&json_object_is_type(list,json_type_array)&&json_object_array_length(list)){
     const char *st=field(json_object_array_get_idx(list,0),"state");
     int id=!strcmp(st,"done")?1:!strcmp(st,"blocked")?2:!strcmp(st,"error")?3:0;
     if(id&&last>=0&&id!=last){LightLock_Lock(&frames);agentEvent=id;LightLock_Unlock(&frames);}
     last=id;
    }
    else last=0;
    if(obj)json_object_put(obj);
   }
  }
  LightLock_Unlock(&wire);
  if(!ok){LightLock_Lock(&frames);linkEvent=-1;LightLock_Unlock(&frames);break;}
  if(!halt)LightEvent_WaitTimeout(&refreshEvent,(s64)pollDelay(unchanged,input)*1000000);

 }
}
static void endWatch(void){
 halt=true;if(reader){LightEvent_Signal(&refreshEvent);waitWorker(reader);threadFree(reader);reader=NULL;}
 watcherFresh=false;fresh=false;linkEvent=agentEvent=0;recordReply(-1,0);
}
static unsigned piPending;
static void beginWatch(void){
 endWatch();LightEvent_Clear(&refreshEvent);typing=false;syncPi("");piPending=0;halt=false;
 reader=threadCreate(readLoop,NULL,131072,0x32,-2,false);
 if(!reader)strcpy(status,L("Недостаточно памяти","Out of memory"));
}
#include "switch.h"
#include "voice.h"
static PiItems piCheck;
static void sendLoop(void *unused){
 LightLock_Lock(&wire);jobOK=false;
 if(jobOp=='I')jobOK=sendPhoto();
 else if(jobOp=='V')jobOK=voiceRequest();
 else if(jobOp=='P'){
  // Re-read the visible prompt before sending navigation. Never send Enter.
  static char verify[30001];
  PiItems live;
  jobOK=snapshot(sid,target,verify,sizeof verify)&&parsePi(verify,&live)&&!memcmp(&live,&piCheck,sizeof live);
  erase(verify,sizeof verify);
  int delta=(int)packet[0]-piCheck.active;
  for(int i=0;i<abs(delta)&&jobOK;i++)jobOK=sendKey(sid,target,delta>0?"down":"up");
  if(jobOK)jobOK=sendKey(sid,target,"tab");
 }else if(jobOp=='/')jobOK=putText(sid,target,"/");
 else if(jobOp=='S')jobOK=putText(sid,target,(char*)packet);
 else if(jobOp=='K')jobOK=sendKey(sid,target,(char*)packet);
 else if(jobOp=='G'){
  int x=0,y=0;
  if(sscanf((char*)packet,"%d,%d",&x,&y)==2&&abs(x)<=12&&abs(y)<=8){
   jobOK=true;
   for(int i=0;i<abs(x)&&jobOK;i++)jobOK=sendKey(sid,target,x<0?"left":"right");
   for(int i=0;i<abs(y)&&jobOK;i++)jobOK=sendKey(sid,target,y<0?"up":"down");
  }
 }
 if(jobOK&&jobOp!='V'){typing=true;LightEvent_Signal(&refreshEvent);}
 LightLock_Unlock(&wire);jobDone=true;
}
static void run(char op,const void *data,u32 len){
 dirty=true;
 if(op=='R'){beginWatch();return;}
 if(sender||len>=sizeof packet||!validId(target,"block:"))return;
 jobOp=op;jobDirect=direct;jobLen=len;jobDone=false;
 memcpy(packet,data,len);packet[len]=0;
 sender=threadCreate(sendLoop,NULL,131072,0x31,-2,false);
 if(!sender)strcpy(status,L("Ошибка запуска передачи","Cannot start transfer"));
}
static void finishJob(bool cancel){
 if(!sender||(!jobDone&&!cancel))return;
 waitWorker(sender);threadFree(sender);sender=NULL;dirty=true;
 erase(packet,jobLen);
 if(jobOp=='I'){
  forgetPhoto();
  if(!cancel)strcpy(status,jobOK?L("Путь к фото вставлен","Photo path pasted"):L("Нет подтверждения от Rex","Upload not confirmed"));
  return;
 }
 if(jobOp=='V'){if(cancel)voiceCancel=true;voiceFinish(jobOK);return;}
 if(jobOp=='P'){
  if(!cancel&&jobOK){piHidden=true;strcpy(status,L("Команда подставлена. Y для Enter","Completed. Y for Enter"));}
  else if(!cancel){piHidden=false;notifyUser(L("Проверьте выбор в Pi","Check selection in Pi"));}
  piPending=0;return;
 }
 if(cancel||!jobOK){strcpy(status,L("Нет ответа. Проверьте Rex.","No response. Check Rex."));return;}
 if(jobOp=='S'&&!jobDirect){draft[0]=0;strcpy(status,L("Вставлено. Y для Enter","Inserted. Press Y for Enter."));}
}
static void pulse(int event){
 if(!ledReady||!prefs.led)return;
 InfoLedPattern pat={0};
 pat.delay=1;pat.smoothing=1;pat.loopDelay=255;
 for(int i=0;i<8;i++){
  pat.redPattern[i]=event==1?0:100;
  pat.greenPattern[i]=event==1?95:event==2?44:0;
 }
 MCUHWC_SetInfoLedPattern(&pat);
}
static void consume(void){
 finishJob(false);
 if(!reader)return;
 LightLock_Lock(&frames);
 if(watcherFresh&&programs&&selected<count){
  Program old=programs[selected];
  if(old.icon!=watcherProgram.icon||old.state!=watcherProgram.state)dirty=true;
  programs[selected]=watcherProgram;watcherFresh=false;
 }
 int agent=agentEvent,connection=linkEvent;
 agentEvent=linkEvent=0;
 int oldMs=replyMs;
 if(connection>0)recordReply(frameMs,osGetTime());
 else if(connection<0||(replyMs>=0&&osGetTime()-replyTime>4000))recordReply(-1,0);
 static u64 pingShown;
 if(prefs.showPing&&oldMs!=replyMs&&(oldMs<0||replyMs<0||osGetTime()-pingShown>=5000)){
  dirty=true;pingShown=osGetTime();
 }
 if(fresh&&!scroll&&!pan){
  char *data=incoming+1;caretRow=caretCol=-1;
  if(incoming[0]=='T'){
   sscanf(data,"%d %d",&caretRow,&caretCol);
   char *nl=strchr(data,'\n');if(nl)data=nl+1;
  }
  if(!strcmp(status,L("Обновление...","Refreshing...")))strcpy(status,L("Готово","Done"));
  strcpy(output,data);if(!piPending){syncPi(data);if(prefs.enablePi&&piMenu.n&&!piHidden&&viewMode==2&&direct){viewMode=0;direct=false;}}fresh=false;dirty=true;
 }
 LightLock_Unlock(&frames);
 if(connection<0)traceEvent("DISCONNECT",0,0,0);
 if(connection&&((connection>0)!=online||connection<0||!strcmp(status,L("Открываю терминал...","Opening terminal...")))){
  online=connection>0;dirty=true;
  if(!online)strcpy(status,L("Связь потеряна. START для повтора","Disconnected. START to retry"));
  if(online&&!strcmp(status,L("Открываю терминал...","Opening terminal...")))strcpy(status,L("Готово","Done"));
  else notifyUser(online?L("Связь восстановлена","Reconnected"):L("Соединение прервано","Disconnected"));
 }
 if(agent){
  traceEvent("AGENT",0,agent,0);
  pulse(agent);if(!recording)playAlert(agent);dirty=true;
  notifyUser(agent==1?L("Задача завершена","Task complete"):agent==2?L("Нужен ответ","Reply needed"):L("Ошибка задачи","Task error"));
 }
}

static bool inputField(char *buf,size_t cap,int max,const char *hint){
 static SwkbdState kb;static char tmp[1024];
 swkbdInit(&kb,SWKBD_TYPE_NORMAL,2,max);
 swkbdSetHintText(&kb,hint);swkbdSetInitialText(&kb,buf);
 if(!keyboardText(&kb,tmp,sizeof tmp)||strlen(tmp)>=cap)return false;
 strcpy(buf,tmp);return true;
}
static bool confirm(const char *title,const char *message){
 u8 *b=bottomFrame();
 panel(b,0,0,320,240,0,SURFACE,CANVAS);
 textUI(b,8,20,304,1,INK,title,true);
 const char *line=message;int y=66;
 while(*line&&y<178){
  textUI(b,13,y,294,0,SUB,line,true);
  line=strchr(line,'\n');if(!line)break;line++;y+=26;
 }
 const char *verb=!strcmp(title,L("Закрыть сессию?","Close session?"))?L("Закрыть","Close"):
  !strcmp(title,L("Удалить черновик?","Discard draft?"))?L("Удалить","Discard"):L("Выйти","Exit");
 padKey(b,13,193,142,34,'B',L("Отмена","Cancel"),2);
 padKey(b,165,193,142,34,'A',verb,0);
 gfxFlushBuffers();gfxScreenSwapBuffers(GFX_BOTTOM,false);
 bool yes=false;
 while(aptMainLoop()){
  gspWaitForVBlank();hidScanInput();u32 k=hidKeysDown();
  if(k&KEY_TOUCH){touchPosition p;hidTouchRead(&p);if(p.py>=193&&p.py<227){
   if(p.px>=13&&p.px<155)k|=KEY_B;
   if(p.px>=165&&p.px<307)k|=KEY_A;
  }}
  if(k&(KEY_B|KEY_START))break;
  if(k&KEY_A){yes=true;break;}
 }
 dirty=true;return yes;
}
#include "padinput.h"
#include "create.h"
static void sessionAction(int action){
 stopOverview();
 char name[145]={0};char op=0;
 viewMode=0;
 if(action==0){
  if(inputField(filter,sizeof filter,32,L("Поиск сессии","Find a session")))loadMenu(1,0);else viewMode=1;
  return;
 }
 if(action==1){filter[0]=0;loadMenu(1,0);return;}
 if(action>=3&&!count)return;
 if(action==2){createShell(true);return;}
 if(action==3){
  if(!inputField(name,sizeof name,36,L("Новое название","New name"))||!name[0]){viewMode=1;return;}
  op='J';
 }else if(action==4)op='F';
 else if(action==5){
  char msg[256];snprintf(msg,sizeof msg,L("Остановить все программы сессии?\n%s\nЭто действие нельзя отменить.","Stop all programs in this session?\n%s\nThis cannot be undone."),names[selected]);
  if(!confirm(L("Закрыть сессию?","Close session?"),msg)){viewMode=1;return;}
  op='Z';strcpy(name,"confirm");
 }else return;
 filter[0]=0;
 const char *v=op=='F'?ids[selected]:name;
 if(!request(op,v,strlen(v)))strcpy(status,L("Не удалось изменить сессию","Could not update session"));
}
static void addText(const char *s){
 if(strlen(draft)+strlen(s)>=sizeof draft)return;
 const char *ptr=draft;int len=0;while(*ptr){rune(&ptr);len++;}
 ptr=s;while(*ptr){rune(&ptr);len++;}
 if(len<=240)strcat(draft,s);else notifyUser(L("Слишком длинный текст","Text is too long"));
}
static void extraInput(u32 k){
 if(k&KEY_B){
  if(viewMode==3)viewMode=2;
  else if(viewMode==2&&symbols)symbols=false;
  else{viewMode=0;direct=false;}
  return;
 }
 if(viewMode==1){
  actionFocus=focusMove(actionFocus,2,6,k);
  if(k&KEY_A){sessionAction(actionFocus);return;}
 }
 if(viewMode==3){
  macroFocus=focusMove(macroFocus,1,4,k);
  if(k&KEY_A){addText(macros[macroFocus]);viewMode=2;return;}
  if(k&KEY_X){
   if(inputField(macros[macroFocus],1024,240,L("Текст команды","Command text"))){
    FILE *f=fopen(DIR "macros.bin","wb");if(f){fwrite(macros,1,sizeof macros,f);fclose(f);}
   }
   return;
  }
 }
 if(viewMode==2){
  if(k&KEY_L){nextLayout();letterFocus=0;return;}
  if((k&KEY_R)&&!(k&KEY_X)){symbols=!symbols;letterFocus=0;return;}
  if(k&KEY_START){if(!direct){viewMode=3;macroFocus=0;}return;}
  if((k&KEY_X)&&(hidKeysHeld()&KEY_R)){caps=!caps;symbols=false;letterFocus=0;return;}
  int size=symbols?44:36;
  if(letterFocus>=size)letterFocus=0;
  letterFocus=focusMove(letterFocus,symbols?11:12,size,k);
  if(k&KEY_X){
   if(direct){if(online)run('K',"backspace",9);}
   else{size_t n=strlen(draft);if(n){do{--n;}while(n&&(draft[n]&192)==128);draft[n]=0;}}
   return;
  }
  if(k&(KEY_A|KEY_Y)){
   char ch[8]=" ";if(k&KEY_A)letterAt(ch,letterFocus);
   if(*ch){if(!direct)addText(ch);else if(online){if(*ch==' ')run('K',"space",5);else run('S',ch,strlen(ch));}}
   return;
  }
 }
 if(viewMode==2&&(k&KEY_SELECT)){openPrefs(2);return;}
 if(!(k&KEY_TOUCH))return;
 touchPosition t;hidTouchRead(&t);int x=t.px,y=t.py;
 if(viewMode==1){
  if(y>=197&&y<227&&x>=13&&x<307)viewMode=0;
  else if(y>=42&&y<168&&(y-42)%42<34&&x>=13&&x<307&&(x-13)%151<143)sessionAction((y-42)/42*2+(x>=164));
  return;
 }
 if(viewMode==3){
  if(y>=210)viewMode=2;
  if(y>=42&&y<190&&(y-42)%37<32&&x>=13&&x<307){
   int i=(y-42)/37;if(x>=220&&x<225)return;
   if(x<220){addText(macros[i]);viewMode=2;}
   else if(inputField(macros[i],1024,240,L("Текст команды","Command text"))){
    FILE *f=fopen(DIR "macros.bin","wb");if(f){fwrite(macros,1,sizeof macros,f);fclose(f);}
   }
  }
  return;
 }
 if(viewMode==2&&x>=196&&x<307&&y>=10&&y<34){openPrefs(2);return;}
 if(viewMode!=2||x<13||x>=307)return;
 char v[8]={0};
 int columns=symbols?11:12,kh=symbols?25:33;
 if(y>=55&&y<55+(symbols?4:3)*kh&&(y-55)%kh<kh-3){
  int col=((x-12)*columns-1)/297;
  if(x>=13+(col+1)*297/columns-3)return;
  letterFocus=(y-55)/kh*columns+col;letterAt(v,letterFocus);
 }else if(y>=157&&y<187){
  if(symbols&&x<101){symbols=false;letterFocus=0;}
  else if(x<57)caps=!caps;
  else if(x>=60&&x<101){symbols=true;letterFocus=0;}
  else if(x>=104&&x<148&&multi()){nextLayout();letterFocus=0;}
  else if(x>=(multi()?151:104)&&x<242)strcpy(v," ");
  else if(x>=245&&acceptDeleteTouch()){
   if(direct){if(online)run('K',"backspace",9);}
   else{size_t n=strlen(draft);if(n){do{n--;}while(n&&(draft[n]&192)==128);draft[n]=0;}}
  }
 }else if(y>=192&&y<227){
  if(x<116)direct=!direct;
  else if(x>=121&&x<226){if(!direct){viewMode=3;macroFocus=0;}else if(online)run('K',"enter",5);}
  else if(x>=231){viewMode=0;direct=false;}
 }
 if(*v){
  if(!direct)addText(v);
  else if(online){if(*v==' ')run('K',"space",5);else run('S',v,strlen(v));}
 }
}

#ifndef THEME_PATH
#define THEME_PATH "sdmc:/3ds/Rex3DS/theme.bin"
#endif
static void readTheme(void){
 FILE *f=fopen(THEME_PATH,"rb");
 int value=f?fgetc(f):EOF;
 if(f)fclose(f);
 firstVisit=value!=0&&value!=1;
 dark=value==1;
 intro=firstVisit?1:0;
}
static bool writeTheme(void){
 FILE *f=fopen(THEME_PATH,"wb");
 if(!f)return false;
 bool ok=fputc(dark?1:0,f)!=EOF;
 return fclose(f)==0&&ok;
}
static bool introInput(u32 k,int x,int y){
 if(intro==1){
  if((k&KEY_B)||(x>=16&&x<122&&y>=195&&y<225)){setupFirst=true;openPrefs(2);return false;}
  if((k&KEY_A)||(x>=128&&x<304&&y>=195&&y<225))intro=2;
  return false;
 }
 if(k&KEY_LEFT)dark=false;
 if(k&KEY_RIGHT)dark=true;
 if(y>=43&&y<139){
  if(x>=12&&x<155)dark=false;
  if(x>=165&&x<308)dark=true;
 }
 if((k&KEY_B)||(y>=193&&y<223&&x>=12&&x<123)){
  if(firstVisit)intro=1;
  else{dark=oldTheme;intro=0;if(themeFromPrefs){setup=3;themeFromPrefs=false;}}
 }else if((k&KEY_A)||(y>=193&&y<223&&x>=131&&x<308)){
  bool initial=firstVisit;
  intro=0;firstVisit=false;if(themeFromPrefs){setup=3;themeFromPrefs=false;}
  if(!writeTheme()){strcpy(status,L("Не удалось сохранить тему на SD","Cannot save theme on SD"));return false;}
  prefs.scheme=dark;saveAppearance();return initial;
 }
 return false;
}
#include "prefinput.h"
#include "actions.h"
#include <sys/stat.h>
#include "migration.h"
int main(void){
 mkdir("sdmc:/3ds",0777);
 mkdir("sdmc:/3ds/Rex3DS",0777);
 bool migrated=migrateSettings();
 static const char *check=DIR "macros.bin";
 FILE *macroFile=fopen(check,"rb");
 if(macroFile){fread(macros,1,sizeof macros,macroFile);fclose(macroFile);for(int i=0;i<4;i++)macros[i][1023]=0;}
 LightEvent_Init(&refreshEvent,RESET_ONESHOT);LightLock_Init(&frames);LightLock_Init(&wire);aptHook(&hook,lifecycle,NULL);
 ledReady=R_SUCCEEDED(mcuHwcInit());
 FILE *pref=fopen("sdmc:/3ds/Rex3DS/zoom.bin","rb");
 if(pref){zoom=savedZoom(fgetc(pref));fclose(pref);}
 uiThread=threadGetCurrent();gfxInitDefault();aptSetHomeAllowed(true);gfxSetDoubleBuffering(GFX_TOP,true);gfxSetDoubleBuffering(GFX_BOTTOM,true);
 u32 *soc=memalign(4096,MIC);
 bool net=soc&&R_SUCCEEDED(socInit(soc,MIC)),ps=R_SUCCEEDED(psInit());
 if(!net||!ps){
  menu=3;strcpy(status,L("Ошибка сети или PS","Network or PS error"));draw();
  while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
  goto done;
 }
 FILE *sf=fopen(DIR "sound.bin","rb");if(sf){soundOn=fgetc(sf)!=0;fclose(sf);}soundStart();
 readLocale();profiles(true);if(!migrated)strcpy(status,L("Проверьте свободное место на SD","Check free space on SD"));readTheme();if(!firstVisit)loadAppearance();if(setupFirst)openPrefs(1);draw();
 if(prefs.autoConnect&&!intro&&!setup&&registered&&*address){
  strcpy(status,L("Автовход... B для отмены","Auto-connect... B to cancel"));dirty=true;draw();
  u64 until=osGetTime()+1600;bool skip=false;
  while(osGetTime()<until){
   if(loginBack()){skip=true;break;}
   gspWaitForVBlank();
  }
  if(!skip)connectRex(false);
  else {strcpy(status,L("Автовход отменён","Auto-connect cancelled"));dirty=true;}
 }
 u64 nextTheme=0,next=osGetTime()+3000;
 while(aptMainLoop()){
  if(prefs.scheme==2&&!intro&&osGetTime()>=nextTheme){bool old=dark;autoAppearance();if(old!=dark)dirty=true;nextTheme=osGetTime()+60000;}
  if(atomic_exchange(&wake,false)){
   selectPressed=false;if(sender&&jobOp=='V')voiceCancel=true;
   soundStart();stopOverview();

   dirty=true;

   if(!intro&&menu!=3){setup=0;rowTouch=-1;viewMode=0;direct=false;toolsPage=0;finishJob(true);endWatch();parkDraft();profiles(false);strcpy(status,L("После сна войдите снова","Sign in again after sleep"));}
  }
  if(!LightLock_TryLock(&wire)){
   if(node)ts3ds_poll(node);
   LightLock_Unlock(&wire);
  }
  perfSample(replyMs);
  heartbeat(setup?10+setup:intro?20+intro:menu,viewMode);
  consume();
  if(!setup&&((menu==1&&prefs.previews)||menu==2))tickOverview();
  draw();hidScanInput();u32 h=hidKeysHeld(),k=padRepeat(hidKeysDown(),h);
  updateDeleteTouch(h&KEY_TOUCH,osGetTime());
  if(k)dirty=true;
  if((k&KEY_START)&&menu==3&&!setup&&!intro){if(confirm(L("Выйти из Rex3DS?","Exit Rex3DS?"),L("Сессии на Mac продолжат работу.","Mac sessions will keep running.")))break;continue;}
  if(setup){
   if(setup==1&&setupFirst&&(k&KEY_B)){
    if(confirm("Rex3DS",L("Завершить настройку позже?","Finish setup later?")))break;
    continue;
   }
   prefsInput(k);continue;
  }
  if(viewMode){
   if(!sender)extraInput(k);
   else if(k)notifyUser(L("Дождитесь ответа Rex","Waiting for Rex"));
   continue;
  }
  if(intro){
   int x=-1,y=-1;
   if(k&KEY_TOUCH){touchPosition touch;hidTouchRead(&touch);x=touch.px;y=touch.py;}
   introInput(k,x,y);
   continue;
  }
  if(menu==3){
   if(k&KEY_B){if(confirm(L("Выйти из Rex3DS?","Exit Rex3DS?"),L("Сессии на Mac продолжат работу.","Mac sessions will keep running.")))break;continue;}
   if(k&KEY_TOUCH){
    touchPosition t;hidTouchRead(&t);
    if(t.px>=170&&t.px<307&&t.py>=10&&t.py<42)k|=KEY_SELECT;
    if(t.px>=13&&t.px<307){
     if(*address&&t.py>=138&&t.py<176)k|=KEY_L;
     if(*address&&t.py>=60&&t.py<136)k|=KEY_X;
     if(t.py>=185&&t.py<227){
      if(*address){if(t.px<128)k|=KEY_Y;else if(t.px>=136)k|=KEY_A;}
      else if(t.px<143)k|=KEY_X;else if(t.px>=151)k|=KEY_Y;
     }
    }
   }
   if(k&KEY_SELECT)openPrefs(3);
   else if(k&KEY_R)toggleDebug();
   else if(k&(KEY_X|KEY_Y)){
    char v[160]={0},host[128]={0};
    bool entered=false;
    if(k&KEY_Y){entered=scanQR(v,true);if(!entered){strcpy(status,L("Сканирование отменено","Scan cancelled"));continue;}}
    else{strcpy(v,address);entered=inputField(v,sizeof v,138,"name.tailnet.ts.net");}
    if(entered&&parseHost(v,host)){strcpy(address,host);if((k&KEY_Y)&&!prefs.reviewHost)connectRex(false);else strcpy(status,L("A для подключения","Press A to connect"));}
    else strcpy(status,L("Нужен адрес HTTPS узла Rex в Tailscale","Enter an HTTPS Tailscale host for Rex"));
   }else if(k&KEY_L)connectRex(true);
   else if(k&KEY_A)connectRex(false);
   continue;
  }
  if(menu){
   if(k&KEY_SELECT){stopOverview();openPrefs(3);continue;}
   k=listTouch(k,h);
   if(online&&(k&KEY_START)){createShell(false);continue;}
   if(!count&&(k&KEY_A)){
    if(!online)loadMenu(menu,0);
    else if(menu==1&&*filter)sessionAction(1);
    else createShell(false);
    continue;
   }
   if(menu==1&&(k&KEY_Y)&&count){actionFocus=0;viewMode=1;continue;}
   if((k&KEY_B)&&menu==1&&*filter){filter[0]=0;loadMenu(1,0);continue;}
   if((k&KEY_B)&&menu==1){profiles(false);continue;}
   if(k&(KEY_X|KEY_START)){int old=selected;loadMenu(menu,page);selectRow(old);}
   else if((k&KEY_B)&&menu==2){
    loadMenu(1,sessionPage);
    for(int i=0;i<count;i++)if(!strcmp(ids[i],sid))selectRow(i);
   }
   else if(k&(KEY_LEFT|KEY_L))selectRow(selected-5);
   else if(k&(KEY_RIGHT|KEY_R))selectRow(selected+5);
   else if(k&KEY_DOWN)selectRow(selected+1);
   else if(k&KEY_UP)selectRow(selected-1);
   else if((k&KEY_A)&&count){
    stopOverview();
    if(menu==1){
     sessionPage=page;strcpy(sid,ids[selected]);strcpy(sessionName,names[selected]);loadMenu(2,0);
    }else{
     openTerminal(selected);next=osGetTime()+3000;
    }
   }
   continue;
  }
  if(toolsPage){
   if(k&KEY_L){toolsPage=toolsPage==1?3:toolsPage-1;toolFocus=0;continue;}
   if(k&KEY_R){toolsPage=toolsPage%3+1;toolFocus=0;continue;}
   if(k&(KEY_X|KEY_Y)){zoomBy(k&KEY_X?-1:1);continue;}
   if(k&KEY_B){toolsPage=0;continue;}
   int keyIndex=-1;
   if(k&KEY_TOUCH){
    touchPosition t;hidTouchRead(&t);
    int x=t.px,y=t.py;
    if(y>=13&&y<42&&x>=178&&x<307&&(x-178)%67<62){
     zoomBy(x<240?-1:1);
    }else if(x>=13&&x<307&&(x-13)%75<69){
     int i=(x-13)/75;
     if(y>=198&&y<227)toolsPage=(i+1)%4;
     else if(y>=50&&y<174&&(y-50)%31<27)keyIndex=(toolsPage-1)*16+(y-50)/31*4+i;
    }
   }
   toolFocus=focusMove(toolFocus,4,16,k);
   if(k&KEY_A)keyIndex=(toolsPage-1)*16+toolFocus;
   if(keyIndex>=0)toolFocus=keyIndex%16;
   if(keyIndex>=0&&online&&!sender&&(keyIndex!=3||!(k&KEY_TOUCH)||acceptDeleteTouch())){
    const char *name=bindings[keyIndex];run('K',name,strlen(name));next=0;pan=scroll=0;
   }
   if(!reader&&!sender&&online&&osGetTime()>next){run('R',NULL,0);next=osGetTime()+3000;}
   continue;
  }
  if(!padHelp&&(k&KEY_SELECT)){selectPressed=true;k&=~KEY_SELECT;}
  if(!padHelp&&(h&KEY_SELECT)){
   if(k&(KEY_L|KEY_R)){
    selectPressed=false;
    if(sender)notifyUser(L("Дождитесь ответа Rex","Waiting for Rex"));
    else{quickSwitch(k&KEY_R?1:-1);next=osGetTime()+3000;}
   }
   continue;
  }
  if(selectPressed&&!(h&KEY_SELECT)){selectPressed=false;k|=KEY_SELECT;}
  if(padHelp&&(k&KEY_SELECT)){padHelp=false;openPrefs(3);continue;}
  if(piVisible()){
   int choice=-1;
   if(k&KEY_TOUCH){
    touchPosition t;hidTouchRead(&t);
    if(t.px>=13&&t.px<307){
     if(t.py>=39&&t.py<189&&(t.py-39)%30<27)choice=piPage*5+(t.py-39)/30;
     if(t.py>=193&&t.py<227){if(t.px<156)k|=KEY_B;if(t.px>=164)k|=KEY_A;}
    }
    k&=~KEY_TOUCH;
   }
   if(k&KEY_B){piHidden=true;continue;}
   if(k&KEY_A)choice=piMenu.active;
   if(choice>=piMenu.n)continue;
   if(choice>=0&&choice<piMenu.n&&!sender){
    u8 index=choice;piCheck=piMenu;
    run('P',&index,1);if(sender)piPending=1;
    continue;
   }
   if(k&(KEY_L|KEY_R)){piHidden=true;}
   if(k&KEY_Y)continue;
  }
  enum QuickAction quick=QUICK_NONE;
  if(padHelp&&(k&KEY_B)){padHelp=false;continue;}
  if(k&KEY_TOUCH){
   touchPosition pos;hidTouchRead(&pos);
   if(padHelp&&pos.px>=13&&pos.px<165&&pos.py>=13&&pos.py<42){padHelp=false;openPrefs(3);continue;}
   if(!padHelp)quick=quickAt(pos.px,pos.py);
   if(quick==QUICK_DELETE&&!acceptDeleteTouch())continue;
   k|=terminalTouch(pos.px,pos.py);
  }
  if(padHelp)continue;
  if(k&(KEY_CPAD_UP|KEY_CPAD_DOWN|KEY_CPAD_LEFT|KEY_CPAD_RIGHT)){
   scrollPad(k);char hint[80];
   snprintf(hint,sizeof hint,L("Строки +%d   Столбец %d","History +%d   Column %d"),scroll,pan+1);
   notifyUser(hint);
  }
  if(sender&&jobOp=='V'){
   if(k&KEY_B){voiceCancel=true;strcpy(status,L("Отменяю...","Cancelling..."));}
   continue;
  }
  if(sender&&!toolsPage){
   if(k&KEY_B){strcpy(status,L("Дождитесь ответа Rex","Waiting for Rex"));}
   else if(k)notifyUser(L("Дождитесь ответа Rex","Waiting for Rex"));
   continue;
  }
  if(quick!=QUICK_NONE){
   if(!online){strcpy(status,L("Нет связи. START для повтора","Offline. START to retry"));continue;}
   if(quick==QUICK_PHOTO){
    if(takePhoto()){run('I',"",0);if(!sender)forgetPhoto();}
   }else if(quick==QUICK_MIC){
    if(captureVoice(true)){run('V',"",0);if(!sender)clearVoice();}
   }else{
    if(quick==QUICK_DELETE)deleteFlash=osGetTime()+105;
    if(quick==QUICK_SLASH){piHidden=false;run('/',"/",1);}
    else{
     const char *name=quick==QUICK_ESCAPE?"escape":quick==QUICK_TAB?"tab":"backspace";
     run('K',name,strlen(name));
    }
    scroll=pan=0;next=0;
   }
   continue;
  }
  if((k&KEY_START)&&(h&KEY_START)){
   u64 pressed=osGetTime();
   while(osGetTime()-pressed<320&&aptMainLoop()){
    gspWaitForVBlank();hidScanInput();
    if(!(hidKeysHeld()&KEY_START)||wake)break;
   }
   if(wake||aptShouldClose())continue;
   if(hidKeysHeld()&KEY_START){
    if(captureVoice(false)){run('V',"",0);if(!sender)clearVoice();}
    continue;
   }
  }
  if((k&KEY_SELECT)){
   if(*draft)strcpy(status,L("B для возврата к списку","Press B to review draft before leaving"));
   else {endWatch();if(!online)profiles(false);else loadMenu(1,sessionPage);}
   continue;
  }
  if(!online&&(k&(KEY_A|KEY_Y))){strcpy(status,L("Нет связи. Проверьте Rex.","Offline. Check Rex."));continue;}
  if(k&(prefs.swapLR?KEY_R:KEY_L)){toolsPage=1;toolFocus=0;continue;}
  if(online&&(k&(KEY_DUP|KEY_DDOWN|KEY_DLEFT|KEY_DRIGHT))){
   const char *arrow=k&KEY_DUP?"up":k&KEY_DDOWN?"down":k&KEY_DLEFT?"left":"right";
   run('K',arrow,strlen(arrow));scroll=pan=0;continue;
  }
  if(k&(prefs.swapLR?KEY_L:KEY_R)){viewMode=2;letterFocus=0;
  }else if(k&KEY_X){
   static SwkbdState kb;static char tmp[1024];
   swkbdInit(&kb,SWKBD_TYPE_NORMAL,2,240);swkbdSetInitialText(&kb,draft);
   if(keyboardText(&kb,tmp,sizeof tmp))strcpy(draft,tmp);
  }else if(k&KEY_B){
   if(*draft&&!confirm(L("Удалить черновик?","Discard draft?"),L("Текст не отправлен. B - остаться.","Unsent text. B to keep editing.")))continue;
   erase(draft,sizeof draft);endWatch();
   if(!online)profiles(false);
   else{
    loadMenu(2,terminalPage);
    for(int i=0;i<count;i++)if(!strcmp(ids[i],target))selectRow(i);
   }
  }
  else if(k&KEY_A){if(*draft)run('S',draft,strlen(draft));else run('K',"tab",3);next=0;}
  else if(k&KEY_Y){
   if(*draft)strcpy(status,L("Сначала A для вставки","Press A to insert first"));
   else {run('K',"enter",5);next=0;}
  }else if((k&KEY_START)||(!reader&&online&&!scroll&&!pan&&osGetTime()>next)){
   if(k&KEY_START){pan=scroll=0;strcpy(status,L("Обновление...","Refreshing..."));}
   if(reader){endWatch();beginWatch();}else run('R',NULL,0);next=osGetTime()+3000;
  }
 }
done:
 voiceCancel=true;stopOverview();clearRows();debugOff();aptUnhook(&hook);finishJob(true);endWatch();
 closeRex();
 clearVoice();clearDrafts();soundStop();if(ledReady)mcuHwcExit();

 if(gyro)HIDUSER_DisableGyroscope();
 gfxSet3D(false);

 if(ps)psExit();
 if(net)socExit();
 free(soc);gfxExit();return 0;
}
