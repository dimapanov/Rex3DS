static void scheduleInput(u32 k,int x,int y){
 if((k&(KEY_B|KEY_SELECT))||(x>=13&&x<307&&y>=193&&y<227)){
  setup=3;prefFocus=0;return;
 }
 if(k&KEY_UP)prefFocus=(prefFocus+2)%3;
 if(k&KEY_DOWN)prefFocus=(prefFocus+1)%3;
 int d=(k&KEY_LEFT)?-1:(k&(KEY_RIGHT|KEY_A))?1:0;
 if(y>=43&&y<77&&x>=13&&x<307&&(x-13)%99<96){
  prefs.scheme=(x-13)/99;prefFocus=0;
 }else{
  if(y>=85&&y<164&&(y-85)%42<37&&x>=13&&x<307){
   prefFocus=1+(y-85)/42;d=x<60?-1:x>=260?1:0;
  }
  if(!d)return;
  if(!prefFocus)prefs.scheme=(prefs.scheme+3+d)%3;
  else{
   u8 *v=prefFocus==1?&prefs.dayHour:&prefs.nightHour;
   do{*v=(*v+d+24)%24;}while(prefs.dayHour==prefs.nightHour);
   prefs.scheme=2;
  }
 }
 autoAppearance();saveAppearance();
}
