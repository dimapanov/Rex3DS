static void toggleDebug(void);
static unsigned folded(const char **s){
 unsigned c=rune(s);
 if((c>='A'&&c<='Z')||(c>=1040&&c<=1071))c+=32;
 return c==1025?1105:c;
}
static bool includesText(const char *hay,const char *needle){
 if(!*needle)return true;
 while(*hay){
  const char *a=hay,*b=needle;
  while(*a&&*b){
   const char *next=b;
   if(folded(&a)!=folded(&next))break;
   b=next;
  }
  if(!*b)return true;
  rune(&hay);
 }
 return false;
}
static void prefsSearch(void){
 if(!inputField(searchTerm,sizeof searchTerm,19,L("Найти настройку","Find a setting")))return;
 hitIndex=hitCount=0;
 for(int i=0;i<SECTIONS;i++)for(int j=0;j<options[i];j++)
  if(includesText(category(i),searchTerm)||includesText(hitName(i,j),searchTerm)||
     (i==TERMINAL&&j==0&&includesText(L("Масштаб","Zoom font size"),searchTerm)))hits[hitCount++]=i*8+j;
 setup=4;
}
static void setSection(int next){
 section=(next+SECTIONS)%SECTIONS;prefFocus=section==THEMES?prefs.palette:0;
}
static void settingsInput(u32 k,int x,int y){
 if((k&(KEY_B|KEY_SELECT))||(x>=13&&x<156&&y>=193&&y<227)){
  if(setup==4)setup=3;
  else{setup=0;viewMode=previousView;}
  return;
 }
 if((k&KEY_X)||(x>=164&&x<307&&y>=193&&y<227)){prefsSearch();return;}
 if(setup==4){
  if(!hitCount)return;
  if(k&KEY_UP)hitIndex=(hitIndex+hitCount-1)%hitCount;
  if(k&KEY_DOWN)hitIndex=(hitIndex+1)%hitCount;
  if(k&KEY_L)hitIndex=hitIndex>=4?hitIndex-4:0;
  if(k&KEY_R)hitIndex=hitIndex+4<hitCount?hitIndex+4:hitCount-1;
  if(x>=13&&x<307&&y>=42&&y<190&&(y-42)%37<34){
   int target=hitIndex/4*4+(y-42)/37;
   if(target<hitCount){hitIndex=target;k|=KEY_A;}
  }
  if(k&KEY_A){setup=3;section=hits[hitIndex]/8;prefFocus=hits[hitIndex]%8;}
  return;
 }
 if((k&KEY_L)||(y>=13&&y<42&&x>=13&&x<74)){setSection(section-1);return;}
 if((k&KEY_R)||(y>=13&&y<42&&x>=246&&x<307)){setSection(section+1);return;}
 int n=options[section];
 if(k&KEY_UP)prefFocus=(prefFocus+n-1)%n;
 if(k&KEY_DOWN)prefFocus=(prefFocus+1)%n;
 int start=section==THEMES?48:49,step=section==THEMES?28:36;
 if(x>=13&&x<307&&y>=start&&y<start+step*n&&(y-start)%step<step-(section==THEMES?2:4)){
  prefFocus=(y-start)/step;
  if(section==TERMINAL&&prefFocus==0&&x>=157){
   if(x<195)zoomBy(-1);
   if(x>=267)zoomBy(1);
   return;
  }
  k|=KEY_A;
 }
 if(!(k&(KEY_A|KEY_LEFT|KEY_RIGHT)))return;
 int delta=k&KEY_LEFT?-1:1,i=prefFocus;
 switch(section){
 case GENERAL:
  setup=i?2:1;pick=english;editMask=enabled;return;
 case INTERFACE:
  if(i==0){if(k&KEY_A){setup=5;prefFocus=0;return;}prefs.scheme=(prefs.scheme+3+delta)%3;autoAppearance();}
  if(i==1)prefs.glass^=1;
  if(i==2)prefs.tint^=1;
  if(i==3)prefs.stereo^=1;
  break;
 case THEMES:
  if(!(k&KEY_A))prefFocus=(prefFocus+PALETTES+delta)%PALETTES;
  prefs.palette=prefFocus;break;
 case TERMINAL:
  if(i==0){if((k&KEY_A)&&zoom==ZOOM_MAX)zoomBy(-ZOOM_MAX);else zoomBy(delta);}
  if(i==1)prefs.showCursor^=1;
  if(i==2)prefs.previews^=1;
  if(i==3)prefs.contrast^=1;
  break;
 case SHORTCUTS:
  if(i==0)prefs.swapLR^=1;
  if(i==2)prefs.enablePi^=1;
  if(i==1)prefs.stickSpeed=(prefs.stickSpeed+3+delta)%3;
  break;
 case ALERTS:
  if(i==0){toggleSounds();return;}
  if(i==1){prefs.volume=(prefs.volume+4+delta)%4;playAlert(1);}
  if(i==2)prefs.led^=1;
  if(i==3)prefs.banners^=1;
  break;
 case SERVER:if(i==0)prefs.autoConnect^=1;else prefs.reviewHost^=1;break;
 case DEBUG:if(i==0){toggleDebug();return;}prefs.showPing^=1;break;
 }
 saveAppearance();
}
