#pragma once
#define L(ru,en) (english?(en):(ru))
#define LOCALE_FILE "sdmc:/3ds/Rex3DS/locale.bin"
static bool english,symbols,setupFirst;
static int setup,previousView,returnIntro,layoutIndex,enabled=3,pick,editMask;
static const char *namesLang[]={"Русский","English"};
static const char *abbr[]={"RU","EN"};
static const char *layout[]={
"йцукенгшщзхъфывапролджэёячсмитьбю.,/",
"ЙЦУКЕНГШЩЗХЪФЫВАПРОЛДЖЭЁЯЧСМИТЬБЮ!?-",
"qwertyuiop[]asdfghjkl;'\\zxcvbnm,./-=",
"QWERTYUIOP{}ASDFGHJKL:\"|ZXCVBNM<>?!@",
 "1234567890.!@#$%^&*()-[]{}<>/\\|_=~`'\":;?,+"};
static bool multi(void){return (enabled&(enabled-1))!=0;}
static bool writeLocale(void){
 unsigned char v[]={1,english,enabled,layoutIndex};
 FILE *f=fopen(LOCALE_FILE,"wb");if(!f)return false;
 bool ok=fwrite(v,1,sizeof v,f)==sizeof v;return fclose(f)==0&&ok;
}
static void readLocale(void){
 unsigned char v[4];FILE*f=fopen(LOCALE_FILE,"rb");
 bool ok=f&&fread(v,1,4,f)==4&&v[0]==1&&v[1]<=1&&v[2]>0&&v[2]<=3&&v[3]<2&&(v[2]&(1<<v[3]));
 if(f)fclose(f);
 if(ok){english=v[1];enabled=v[2];layoutIndex=v[3];}
 else {setupFirst=true;setup=1;pick=0;}
}
static void nextLayout(void){
 if(!multi())return;
 do{layoutIndex=(layoutIndex+1)%2;}while(!(enabled&(1<<layoutIndex)));
 symbols=false;writeLocale();
}
