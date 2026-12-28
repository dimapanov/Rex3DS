static void keyHint(u8*f,int x,int cy,char k,int fg,int bg){
 char name[]={k,0};
 textUI(f,x+4,cy-9,22,1,mix(bg,WHITE,134),name,true);
 textUI(f,x+4,cy-10,22,1,fg,name,true);
 box(f,x+29,cy-7,1,14,mix(bg,0,45));
 box(f,x+30,cy-7,1,14,mix(bg,WHITE,61));
}
static void padKey(u8 *b,int x,int y,int w,int h,char k,const char *label,int mode){
 int base=mode==2?PRIMARY:mode==1?SELECTED:T(0xecebf1,0x383b40);
 int fg=mode==2?ONPRIMARY:INK;
 int radius=h>=40?9:6,depthPx=h>=40?4:3;
 int foot=mix(base,0,dark?118:74),rim=mix(base,0,dark?145:90);
 panel(b,x,y,w,h,radius,rim,mix(rim,CANVAS,50));
 panel(b,x+1,y+1,w-2,h-2,radius,mix(base,0,38),foot);
 panel(b,x+1,y+1,w-2,h-depthPx-1,radius,mix(base,WHITE,prefs.glass?165:94),mix(base,WHITE,19));
 panel(b,x+2,y+2,w-4,h-depthPx-3,radius-1,mix(base,WHITE,prefs.glass?57:22),mix(base,0,15));
 int cy=y+(h-depthPx)/2+1;
 keyHint(b,x,cy,k,fg,base);
 textUI(b,x+33,cy-8,w-37,0,fg,label,true);
}
static void button(u8*f,int x,int y,int w,char k,const char *s,bool primary){
 padKey(f,x,y,w,30,k,s,primary?2:0);
}

// The outline belongs to the physical key name, not to the full label.
static void keyOutline(u8*f,int x,int y,int w,const char *s,int bg){
 int stroke=mix(bg,INK,154);
 panel(f,x,y+1,w,21,6,stroke,stroke);
 panel(f,x,y,w,20,6,stroke,stroke);
 panel(f,x+1,y+1,w-2,18,5,bg,bg);
 textUI(f,x+1,y+2,w-2,0,INK,s,true);
}
static void settingsLink(u8*b,int x,int y){
 keyOutline(b,x,y,58,"SELECT",SURFACE);
 textUI(b,x+63,y+3,78,0,INK,L("Настройки","Settings"),false);
}
