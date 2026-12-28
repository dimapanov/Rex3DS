#pragma once
enum { PALETTES=5, SECTIONS=8 };
typedef struct {
 u8 version,scheme,glass,tint,palette,autoConnect,showCursor,previews,swapLR,stickSpeed,led,banners,volume,stereo,contrast,dayHour,nightHour,reviewHost,showPing,enablePi;
} Preferences;
static Preferences prefs={1,0,1,1,0,1,1,1,0,1,1,1,2,1,0,7,19,0,1,1};
static int section=1;
static bool registered,saveWarning;
static int progressStep;
static const char *paletteNames[]={"Rex","Midnight","Paper","Forest","Dusk"};
// background, text, cursor, then ANSI 0..7
static const int colors[PALETTES][11]={
 {0},
 {0x101522,0xdbe7ff,0x77ddff,0x7787a7,0xff808f,0x7adbb6,0xffcf80,0x80b5ff,0xd9a4ff,0x78d6ed,0xe2edff},
 {0xfff9eb,0x372d29,0xa14a16,0x342820,0xb02c37,0x1b6848,0x875508,0x355495,0x873573,0x08616c,0x6d6159},
 {0x10241e,0xddf8de,0xb2ec8b,0x849687,0xff9889,0xa0e7a3,0xf2d98c,0x8bc4ed,0xe2b4ff,0x78e4d7,0xe5f2e7},
 {0x241a32,0xfaeaff,0xffb1ca,0x967ea7,0xff92ae,0x9fe5bc,0xffcf8d,0xa8bcff,0xe4a7ff,0x8de4e4,0xf8eaff}
};
static int termBg(void){return prefs.palette?colors[prefs.palette][0]:T(0xfcfbfa,0x101214);}
static int termFg(void){return prefs.palette?colors[prefs.palette][1]:INK;}
static int termCursor(void){return prefs.palette?colors[prefs.palette][2]:TEAL;}
static int accentColor(void){return !prefs.tint?0x3181ed:prefs.palette?colors[prefs.palette][2]:T(0x7143c0,0x87c4ff);}
static int focusColor(void){if(dark)return prefs.tint?0x25466b:0x34383d;return prefs.tint&&!prefs.palette?T(0xe5dcff,0x25466b):mix(SURFACE,accentColor(),dark?72:50);}
#define PREF_FILE "sdmc:/3ds/Rex3DS/display.bin"
static bool darkAt(int h,int d,int n){return d<n?(h<d||h>=n):(h<d&&h>=n);}
static void autoAppearance(void){
 if(prefs.scheme==2){
  time_t now=time(NULL);struct tm *tm=localtime(&now);
  if(tm){
   int h=tm->tm_hour,d=prefs.dayHour,n=prefs.nightHour;
   dark=darkAt(h,d,n);
  }
 }else dark=prefs.scheme==1;
}
static void loadAppearance(void){
 Preferences file;
 prefs.scheme=dark;
 FILE*f=fopen(PREF_FILE,"rb");if(!f)return;
 bool ok=fread(&file,1,sizeof file,f)==sizeof file;fclose(f);
 if(!ok||file.version!=1||file.palette>=PALETTES||file.scheme>2||file.volume>3||file.stickSpeed>2||file.dayHour>23||file.nightHour>23||file.dayHour==file.nightHour)return;
 const u8 *bytes=(const u8*)&file;
 for(size_t i=2;i<sizeof file;i++)if(i!=4&&i!=9&&i!=12&&i!=15&&i!=16&&bytes[i]>1)return;
 prefs=file;autoAppearance();
}
static void saveAppearance(void){
 FILE*f=fopen(PREF_FILE,"wb");saveWarning=!f;
 if(f){bool ok=fwrite(&prefs,1,sizeof prefs,f)==sizeof prefs;saveWarning=fclose(f)!=0||!ok;}
}
