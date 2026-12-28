#pragma once
typedef struct {char prefix[65],name[10][65],desc[10][128];int n,active;} PiItems;
static PiItems piMenu;
static bool piHidden;
static int piPage;

static bool piChar(unsigned char c){
 return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c==':'||c=='.';
}
static const char *piLine(const char *s,char line[384]){
 int n=0;
 while(*s&&*s!='\n'){
  unsigned char c=*s++;
  if(c==27&&*s=='['){
   s++;while(*s&&*s!='\n'&&(*s<'@'||*s>'~'))s++;
   if(*s&&*s!='\n')s++;
  }else if(c==27&&*s==']'){
   s++;while(*s&&*s!='\n'&&*s!=7&&*s!=27)s++;
   if(*s==7)s++;else if(*s==27&&s[1]=='\\')s+=2;
  }else if(c>=32&&n<383)line[n++]=c;
 }
 while(n&&line[n-1]==' ')n--;
 line[n]=0;return *s?s+1:s;
}
static bool parsePi(const char *s,PiItems *out){
 memset(out,0,sizeof *out);out->active=-1;
 int phase=0;char line[384];
 while(*s){
  s=piLine(s,line);char *p=line;while(*p==' ')p++;
  if(*p=='/'&&phase<2){
   int len=1;while(piChar(p[len]))len++;
   if(!p[len]&&len<=64){strcpy(out->prefix,p);phase=1;continue;}
  }
  if(phase==1){
   if(!strncmp(p,"───",9)||!strncmp(p,"━━━",9)||!strncmp(p,"---",3))phase=2;
   else phase=0;
   continue;
  }
  if(phase!=2)continue;
  bool active=!strncmp(p,"→ ",4);
  if(active)p+=4;
  if(*p=='/')p++;
  int len=0;while(piChar(p[len]))len++;
  if(!len||len>64||(p[len]&&p[len]!=' ')||out->n>=10)break;
  int i=out->n++;
  memcpy(out->name[i],p,len);
  if(active)out->active=i;
  p+=len;while(*p==' ')p++;
  snprintf(out->desc[i],128,"%.126s",p);
 }
 if(out->active<0){memset(out,0,sizeof *out);return false;}
 return true;
}
static void syncPi(const char *text){
 PiItems next;
 parsePi(text,&next);
 if(!next.n){piHidden=false;piPage=0;}
 if(strcmp(piMenu.prefix,next.prefix))piHidden=false;
 if(memcmp(&piMenu,&next,sizeof next)){piPage=next.active>0?next.active/5:0;}
 piMenu=next;
}
static bool piVisible(void){return prefs.enablePi&&piMenu.n&&!piHidden&&online&&!padHelp&&!toolsPage&&!viewMode;}
static void drawPi(u8*b){
 textUI(b,10,12,190,1,INK,L("Команды Pi","Pi commands"),false);
 textUI(b,190,14,120,0,TEAL,L("Без Enter","No Enter"),true);
 for(int j=0;j<5&&piPage*5+j<piMenu.n;j++){
  int i=piPage*5+j,y=39+30*j;char title[68];
  snprintf(title,sizeof title,"/%s",piMenu.name[i]);
  int fill=i==piMenu.active?SELECTED:T(0xecebf1,0x303337);
  panel(b,13,y,294,27,6,fill,fill);
  textUI(b,18,y+6,115,0,INK,title,false);
  textUI(b,138,y+6,163,0,SUB,piMenu.desc[i],false);
 }
 padKey(b,13,193,143,34,'B',L("Скрыть","Hide"),0);
 padKey(b,164,193,143,34,'A',L("Подставить","Complete"),2);
}
