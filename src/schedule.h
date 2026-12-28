static void scheduleScreen(u8*b){
 textUI(b,13,13,294,1,INK,L("Оформление","Appearance"),true);
 for(int i=0;i<3;i++)tileButton(b,13+i*99,43,96,34,schemeName(i),i==prefs.scheme);
 for(int i=0;i<2;i++){
  int y=85+42*i;
  tileButton(b,13,y,47,37,"-",false);
  char title[48];snprintf(title,sizeof title,"%s    %02u:00",schemeName(i),i?prefs.nightHour:prefs.dayHour);
  tileButton(b,65,y,190,37,title,prefFocus==1+i);
  tileButton(b,260,y,47,37,"+",false);
 }
 textUI(b,13,170,294,0,SUB,L("Часы 3DS   /   Интервал в один час","3DS clock   /   One-hour steps"),true);
 padKey(b,13,193,294,34,'B',L("Готово","Done"),2);
}
