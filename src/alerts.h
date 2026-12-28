#pragma once
#include "samples.h"
static bool soundOn=true,audioReady;
static void *soundData[3];
static void soundStop(void){
 if(audioReady){CSND_SetPlayState(8,0);csndExecCmds(true);csndExit();audioReady=false;}
 for(int i=0;i<3;i++){if(soundData[i])linearFree(soundData[i]);soundData[i]=NULL;}
}
static void soundStart(void){
 if(audioReady||!soundOn||R_FAILED(csndInit()))return;
 audioReady=true;
 for(int i=0;i<3;i++){
  soundData[i]=linearAlloc(lengths[i]);
  if(!soundData[i]){soundStop();return;}
  memcpy(soundData[i],clips[i],lengths[i]);
  GSPGPU_FlushDataCache(soundData[i],lengths[i]);
 }
}
static void playAlert(int event){
 if(!audioReady||!soundOn||event<1||event>3)return;
 int i=event-1;
 csndPlaySound(8,SOUND_FORMAT_16BIT|SOUND_ONE_SHOT,24000,(prefs.volume+1)*0.22f,0,soundData[i],soundData[i],lengths[i]);
}
static void toggleSounds(void){
 soundOn=!soundOn;
 if(soundOn){soundStart();playAlert(1);}else soundStop();
 FILE*f=fopen("sdmc:/3ds/Rex3DS/sound.bin","wb");
 if(f){fputc(soundOn,f);fclose(f);}
}
