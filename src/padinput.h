// Require stable lift-off before accepting a new Backspace touch.
// Physical X and directional repeat remain independent.
static bool deleteLatched;
static u64 liftedAt;
static void updateDeleteTouch(bool held,u64 now){
 if(held||!deleteLatched){liftedAt=0;return;}
 if(!liftedAt)liftedAt=now;
 else if(now-liftedAt>=25){deleteLatched=false;liftedAt=0;}
}
static bool acceptDeleteTouch(void){
 if(deleteLatched)return false;
 deleteLatched=true;liftedAt=0;return true;
}
static int rowTouch=-1,rowOrigin,rowTop;
static bool rowMoved;
static u32 listTouch(u32 k,u32 held){
 touchPosition p;
 if((k|held)&KEY_TOUCH)hidTouchRead(&p);
 if(k&KEY_TOUCH){
  rowTouch=-1;
  if(p.px<13||p.px>=307)return 0;
  if(p.py>=13&&p.py<39){
   if(p.px>=228)return online?KEY_START:KEY_X;
   if(p.px>=129&&p.px<223&&online)return menu==1&&count?KEY_Y:KEY_X;
  }else if(count<=5&&p.py>=193&&p.py<227)return p.px>=13&&p.px<155?KEY_B:p.px>=165&&p.px<307?KEY_A:0;
  else if(count>5&&p.py>=193&&p.py<227)return p.px<89?KEY_L:p.px>=231?KEY_R:p.px>=97&&p.px<223?KEY_A:0;
  else if(p.py>=42&&p.py<192&&page+(p.py-42)/30<count){
   rowTouch=page+(p.py-42)/30;rowOrigin=p.py;rowTop=page;rowMoved=false;
   selectRow(rowTouch);
  }
 }
 if(rowTouch>=0){
  if(held&KEY_TOUCH){
   int dy=rowOrigin-p.py;
   if(abs(dy)>9)rowMoved=true;
   if(rowMoved){
    int top=rowTop+(dy+(dy>0?15:-15))/30;
    if(top>count-5)top=count-5;
    if(top<0)top=0;
    page=top;selectRow(top+rowTouch-rowTop);dirty=true;
   }
   return 0;
  }
  rowTouch=-1;
  if(!rowMoved)return KEY_A;
 }
 return k;
}
static u32 padRepeat(u32 k,u32 held){
 static u64 due;static u32 last;
 u32 dirs=held&(KEY_UP|KEY_RIGHT|KEY_LEFT|KEY_DOWN);
 u64 now=osGetTime();
 if(dirs!=last||!dirs){last=dirs;due=now+320;}
 else if(now>=due){k|=dirs;due=now+100;}
 return k;
}
static int focusMove(int cur,int width,int size,u32 k){
 if(k&KEY_LEFT)return cur%width?cur-1:cur+width-1;
 if(k&KEY_RIGHT)return cur%width==width-1?cur+1-width:cur+1;
 if(k&KEY_UP)return (cur+size-width)%size;
 if(k&KEY_DOWN)return (cur+width)%size;
 return cur;
}
static void zoomBy(int d){
 int next=zoom+d;
 if(next<0||next>ZOOM_MAX||next==zoom)return;
 zoom=next;
 pan=scroll=0;dirty=true;
 FILE *f=fopen(DIR "zoom.bin","wb");if(f){fputc(zoomCode[zoom],f);fclose(f);}
}
static u32 terminalTouch(int x,int y){
 if(padHelp){
  if(y>=13&&y<43&&x>=227&&x<307){padHelp=false;return 0;}
  if(x>=13&&x<307&&y>=48&&y<200&&(y-48)%38<34&&(x-13)%151<143){
   const u32 keys[]={prefs.swapLR?KEY_L:KEY_R,prefs.swapLR?KEY_R:KEY_L,KEY_X,KEY_A,KEY_Y,KEY_B,KEY_SELECT,KEY_START};
   padHelp=false;return keys[((y-48)/38)*2+(x-13)/151];
  }
  return 0;
 }
 if(x>=273&&x<307&&y>=13&&y<45){padHelp=true;return 0;}
 if(x<13||x>=307)return 0;
 if(x>=INPUT_LEFT&&x<INPUT_LEFT+INPUT_WIDTH&&y>=INPUT_TOP&&y<INPUT_TOP+INPUT_HEIGHT)return prefs.swapLR?KEY_L:KEY_R;
 if(y>=180&&y<227){
  if(x<156)return prefs.swapLR?KEY_R:KEY_L;
  if(x>=164)return *draft?KEY_A:KEY_Y;
 }
 return 0;
}
static void scrollPad(u32 k){
 int step=1<<prefs.stickSpeed;
 if(k&KEY_CPAD_UP)scroll+=step;
 if(k&KEY_CPAD_DOWN)scroll=scroll>step?scroll-step:0;
 if(k&KEY_CPAD_LEFT)pan=pan>step*2?pan-step*2:0;
 if(k&KEY_CPAD_RIGHT)pan=pan+step*2>maxpan?maxpan:pan+step*2;
}
