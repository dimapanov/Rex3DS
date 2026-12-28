#pragma once
static void deviceIcon(u8*t,int x,int y,int i,int fg,int bg){
 if(i==0){
  panel(t,x-15,y-11,30,14,3,fg,fg);box(t,x-11,y-9,22,10,bg);
  panel(t,x-15,y+4,30,11,3,fg,fg);box(t,x-8,y+5,16,8,bg);
  box(t,x-13,y+8,4,1,bg);box(t,x-12,y+7,1,3,bg);box(t,x+10,y+7,2,2,bg);
 }else if(i==1){
  for(int j=0;j<9;j++){
   int c=j==3||j==4||j==5||j==7?fg:mix(bg,fg,96);
   panel(t,x-12+9*(j%3),y-11+9*(j/3),6,6,-3,c,c);
  }
 }else{
  panel(t,x-16,y-10,32,21,3,fg,fg);box(t,x-14,y-8,28,17,bg);
  panel(t,x-20,y+12,40,3,1,fg,fg);label(t,x-7,y-6,2,1,fg,">_");
 }
}
static void serverTop(u8*t){
 wallpaper(t);int off=layer(-1);
 panel(t,9+off,8,382,224,13,SURFACE,CANVAS);
 rexIcon(t,21+layer(1),19,23,rex23);
 textUI(t,51,20,202,1,INK,*address?L("Подключение","Connection"):L("Добавление сервера","Add a server"),false);
 textUI(t,266,23,108,0,SUB,"Rex3DS  1.7.2",true);
 box(t,22,50,356,1,mix(SURFACE,SUB,48));
 if(!*address){
  const char*lines[]={L("Откройте настройки Rex на Mac","Open Rex settings on your Mac"),"Remote Hosts > Pair with This Mac",L("Нажмите Y и наведите камеру на QR","Press Y and point the camera at the QR")};
  for(int i=0;i<3;i++){
   int y=62+40*i;char num[2]={'1'+i,0};
   panel(t,24,y,28,28,7,SELECTED,SELECTED);textUI(t,24,y+4,28,1,INK,num,true);
   textUI(t,62,y+4,308,1,INK,lines[i],false);
  }
 }else{
  for(int i=0;i<3;i++){
   int x=76+i*124+layer(1);
   bool good=i==0||(i==1&&registered)||(i==2&&progressStep>=8);
   int bg=good?mix(SURFACE,TEAL,40):SELECTED,fg=good?TEAL:INK;
   if(i<2)for(int j=0;j<8;j++)panel(t,x+33+j*8,84,4,3,1,mix(SURFACE,SUB,116),mix(SURFACE,SUB,116));
   panel(t,x-26,61,52,48,10,bg,bg);deviceIcon(t,x,83,i,fg,bg);
   textUI(t,x-60,112,120,0,fg,i==0?"3DS XL":i==1?"Tailscale":"Rex",true);
  }
  textUI(t,18,135,364,1,INK,address,true);
  textUI(t,18,159,364,0,SUB,registered?L("Регистрация на SD сохранена","Registration saved on SD"):L("Для первого входа понадобится телефон","First sign-in requires a phone"),true);
 }
 if(progressStep){
  for(int i=0;i<9;i++){int c=i<progressStep?TEAL:SELECTED;panel(t,24+i*39,185,35,4,2,c,c);}
 }else box(t,22,185,356,1,mix(SURFACE,SUB,48));
 textUI(t,18,198,364,0,TEAL,status,true);
}
