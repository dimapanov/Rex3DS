static void drawList(u8 *b){
 char tmp[64];
 snprintf(tmp,sizeof tmp,"%s  %d",menu==1?(*filter?L("Поиск","Results"):L("Сессии","Sessions")):L("Окна","Shells"),count);
 textUI(b,13,14,114,1,INK,tmp,false);
 if(menu==1&&count)tileButton(b,129,13,94,26,L("Y  Действия","Y  Actions"),false);
 else if(online)tileButton(b,129,13,94,26,L("X  Обнов.","X  Reload"),false);
 tileButton(b,228,13,79,26,online?L("+ Создать","+ New"):L("X  Обнов.","X  Reload"),online);
 for(int j=0;j<5&&page+j<count;j++){
  int i=page+j,y=42+j*30;
  bool active=i==selected;
  if(active)panel(b,13,y,286,29,8,SELECTED,SELECTED);
  else if(j&&selected!=i-1)box(b,45,y,251,1,T(0xe1dfea,0x323538));
  int badge=active?T(0x7143c0,0x97caff):T(0xeae6ef,0x292d31);
  panel(b,16,y+3,25,23,6,badge,badge);
  if(menu==1){
  snprintf(tmp,sizeof tmp,"%02d",i+1);
  textUI(b,16,y+7,25,0,active?T(WHITE,0x0b223d):SUB,tmp,true);
  }else drawProgram(b,18,y+4,true,rowProgram(i),active?SELECTED:SURFACE);
  textUI(b,49,y+4,225,1,INK,names[i],false);
  if(active)textUI(b,274,y+5,25,1,INK,">",true);
 }
 if(count>5){
  int size=149*5/count;if(size<10)size=10;
  panel(b,303,42,4,149,-2,T(0xe0dce5,0x373a3f),T(0xe0dce5,0x373a3f));
  panel(b,303,42+(149-size)*page/(count-5),4,size,-2,T(0x7652b0,0x87c4ff),T(0x7652b0,0x87c4ff));
 }
 if(!count){
  textUI(b,13,81,294,1,INK,!online?L("Сервер не ответил","Server unavailable"):menu==1&&*filter?L("Ничего не найдено","No matches"):menu==1?L("Нет сессий","No sessions"):L("Нет терминалов","No terminals"),true);
  textUI(b,13,111,294,0,SUB,menu==1&&*filter?filter:!online?L("Проверьте сеть и повторите","Check your connection"):menu==1?L("Создайте первую сессию Rex","Create your first Rex session"):L("Создайте терминал в этой сессии","Create a terminal in this session"),true);
  padKey(b,13,193,142,34,'B',L("Назад","Back"),0);
  padKey(b,165,193,142,34,'A',!online?L("Повторить","Retry"):menu==1&&*filter?L("Сбросить","Reset"):L("Создать","Create"),2);
  return;
 }
 if(count<=5){
  padKey(b,13,193,142,34,'B',L("Назад","Back"),0);
  padKey(b,165,193,142,34,'A',L("Открыть","Open"),2);
  return;
 }
 padKey(b,13,193,76,34,'L',"- 5",0);
 padKey(b,97,193,126,34,'A',L("Открыть","Open"),count?2:0);
 padKey(b,231,193,76,34,'R',"+ 5",0);
}

enum QuickAction { QUICK_NONE, QUICK_SLASH, QUICK_ESCAPE, QUICK_TAB, QUICK_DELETE, QUICK_PHOTO, QUICK_MIC };
enum { INPUT_LEFT=13, INPUT_TOP=53, INPUT_HEIGHT=53, INPUT_WIDTH=181, MIC_LEFT=202, MIC_WIDTH=105 };
static const struct {int x,w;const char *name;} shortcuts[]={
 {13,69,"/"},{88,69,"Esc"},{163,69,"Tab"},{238,69,""}
};
static enum QuickAction quickAt(int x,int y){
 if(x>=231&&x<265&&y>=13&&y<45)return QUICK_PHOTO;
 if(y>=INPUT_TOP&&y<INPUT_TOP+INPUT_HEIGHT&&x>=MIC_LEFT&&x<MIC_LEFT+MIC_WIDTH)return QUICK_MIC;
 if(y<114||y>=150)return QUICK_NONE;
 for(int i=0;i<4;i++)if(x>=shortcuts[i].x&&x<shortcuts[i].x+shortcuts[i].w)return (enum QuickAction)(i+1);
 return QUICK_NONE;
}
static u64 deleteFlash;
static void quickRow(u8*b){
 int color=T(0xecebef,0x303338);
 for(int i=0;i<4;i++){
  int x=shortcuts[i].x,w=shortcuts[i].w;
  if(i==3&&deleteFlash)color=SELECTED;
  panel(b,x,114,w,36,7,mix(color,SUB,48),mix(color,SUB,85));
  panel(b,x,114,w,34,7,mix(color,WHITE,17),color);
  if(i<3)textUI(b,x,121,w,1,INK,shortcuts[i].name,true);
  else{
   int c=INK,mid=x+w/2;
   for(int j=-7;j<=7;j++){
    int left=mid-12+abs(j);
    box(b,left,131+j,abs(j)==7?mid+12-left:2,1,c);
    box(b,mid+11,131+j,2,1,c);
   }
   for(int d=-3;d<=3;d++){
    box(b,mid+2+d,131+d,2,1,c);box(b,mid+2-d,131+d,2,1,c);
   }
  }
 }
}
static void dictateKey(u8*b){
 int base=SELECTED,c=T(0x543b91,0xafd9ff);
 panel(b,MIC_LEFT,INPUT_TOP,MIC_WIDTH,INPUT_HEIGHT,9,mix(base,SUB,50),mix(base,SUB,90));
 panel(b,MIC_LEFT,INPUT_TOP,MIC_WIDTH,INPUT_HEIGHT-2,9,mix(base,WHITE,17),base);
 const char *caption=L("Диктовка","Dictate");
 int width=0;for(const char *p=caption;*p;)width+=ui[0][glyph(&p)][0];
 int x=MIC_LEFT+(MIC_WIDTH-20-width)/2;
 panel(b,x,73,15,12,-6,c,c);
 panel(b,x+2,71,11,12,-5,base,base);
 box(b,x,72,15,5,base);
 panel(b,x+4,68,7,13,-3,c,c);
 box(b,x+6,84,3,4,c);box(b,x+3,87,9,2,c);
 textUI(b,x+20,71,width,0,INK,caption,false);
}
static void terminalPad(u8 *b){
 if(padHelp){
  settingsLink(b,13,16);
  tileButton(b,227,13,80,30,L("B Назад","B Back"),true);
  const char *names[]={prefs.swapLR?"L":"R",prefs.swapLR?"R":"L","X","A","Y","B","SELECT","START"};
  const char *meaning[]={L("Клавиатура","Keyboard"),L("Спецклавиши","Keys and zoom"),L("Редактор","Editor"),*draft?L("Вставить","Paste"):"Tab","Enter",L("Назад","Back"),L("Сессии","Sessions"),L("Обновить","Refresh")};
  for(int i=0;i<8;i++){
   int x=13+151*(i%2),y=48+38*(i/2);
   panel(b,x,y,143,34,7,T(0xeae7ef,0x30343a),T(0xeae7ef,0x30343a));
   int off=i>=6?68:34;
   if(i<6)keyHint(b,x,y+17,names[i][0],INK,T(0xeae7ef,0x30343a));
   else keyOutline(b,x+5,y+6,58,names[i],T(0xeae7ef,0x30343a));
   textUI(b,x+off,y+9,141-off,0,INK,meaning[i],false);
  }
  textUI(b,5,205,310,0,SUB,L("SELECT + L / R   Сменить окно","SELECT + L / R   Switch terminal"),true);
  return;
 }
 char title[160];
 if(count>1)snprintf(title,sizeof title,"%d/%d  %.126s",selected+1,count,names[selected]);
 else snprintf(title,sizeof title,"%.150s",*draft||!*sessionName?L("Черновик","Draft"):sessionName);
 drawProgram(b,13,18,true,rowProgram(selected),SURFACE);
 
 char ping[24];
 if(prefs.showPing&&online&&replyMs>=0)snprintf(ping,sizeof ping,L("%d мс","%d ms"),replyMs);
 else strcpy(ping,online?L("Онлайн","Online"):L("Нет связи","Offline"));
 const int helpX=273;
 int width=0;
 for(const char *p=ping;*p;)width+=ui[0][glyph(&p)][0];
 int pingX=231-8-width;
 textUI(b,42,17,pingX-63,1,INK,title,false);
 panel(b,231,13,34,32,12,SELECTED,SELECTED);
 panel(b,238,23,20,14,4,INK,INK);
 panel(b,244,20,8,5,2,INK,INK);
 panel(b,243,25,10,10,-5,SELECTED,SELECTED);
 panel(b,245,27,6,6,-3,INK,INK);
 panel(b,pingX-13,26,7,7,-3,online?TEAL:SUB,online?TEAL:SUB);
 textUI(b,pingX,21,width,0,SUB,ping,false);
 panel(b,helpX,13,34,32,12,SELECTED,SELECTED);
 textUI(b,helpX,19,34,1,INK,"?",true);
 int edge=T(0xdcd6e7,0x393e44),paper=T(WHITE,0x1b1d20);
 panel(b,INPUT_LEFT,INPUT_TOP,INPUT_WIDTH,INPUT_HEIGHT,9,edge,edge);
 panel(b,INPUT_LEFT+1,INPUT_TOP+1,INPUT_WIDTH-2,INPUT_HEIGHT-2,8,paper,paper);
 dictateKey(b);
 if(*draft){
  const char *tail=draft+strlen(draft);int n=0,lines=1,col=0;
  while(tail>draft&&n<240){
   const char *before=tail-1;while(before>draft&&(*before&192)==128)before--;
   if(*before=='\n'||col==23){if(++lines>3)break;col=0;}
   if(*before!='\n')col++;
   n++;tail=before;
  }
  label(b,23,60,23,3,INK,tail);
 }else{
  const char *hint=L("Клавиатура","Keyboard");
  int width=0;for(const char *p=hint;*p;)width+=ui[1][glyph(&p)][0];
  int x=INPUT_LEFT+(INPUT_WIDTH-39-width)/2,c=T(0x7143bf,0x80baff);
  panel(b,x,70,31,19,4,c,c);panel(b,x+2,72,27,15,3,paper,paper);
  for(int row=0;row<2;row++)for(int col=0;col<6;col++)box(b,x+4+col*4,74+row*4,2,2,c);
  box(b,x+9,83,13,2,c);
  textUI(b,x+39,69,width,1,SUB,hint,false);
 }
 quickRow(b);
 bool idle=!*status||!strcmp(status,L("Готово","Done"));
 textUI(b,13,157,294,0,idle?SUB:TEAL,idle?(*draft?L("Вставка без Enter","Paste without Enter"):L("Клавиши сразу отправляются в Rex","Keys go straight to Rex")):status,true);
 padKey(b,13,180,143,47,prefs.swapLR?'R':'L',L("Спецклавиши","Special keys"),0);
 padKey(b,164,180,143,47,*draft?'A':'Y',*draft?L("Вставить","Paste"):"Enter",online?2:0);
}
