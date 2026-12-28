static const char *hitName(int i,int j){return i==THEMES?(j?paletteNames[j]:L("Как интерфейс","Match interface")):optionName(i,j);}
static void searchScreen(u8*b){
 textUI(b,10,12,300,1,INK,*searchTerm?searchTerm:L("Все настройки","All settings"),true);
 int first=hitIndex/4*4;
 for(int k=0;k<4&&first+k<hitCount;k++){
  int item=hits[first+k],i=item/8,j=item%8,y=42+37*k;
  int color=first+k==hitIndex?SELECTED:T(0xecebf1,0x302e39);
  panel(b,13,y,294,34,6,color,color);
  settingIcon(b,17,y+8,i);
  textUI(b,43,y+9,159,0,INK,hitName(i,j),false);
  textUI(b,204,y+9,103,0,SUB,category(i),true);
 }
 if(!hitCount)textUI(b,10,102,300,1,SUB,L("Ничего не найдено","No matches"),true);
 padKey(b,13,193,143,34,'B',L("Назад","Back"),0);
 padKey(b,164,193,143,34,'X',L("Изменить","Edit"),1);
}
