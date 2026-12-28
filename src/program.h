#pragma once
#include <strings.h>
#include "program_glyphs.h"
typedef struct { u8 icon,state; } Program;
static Program *programs;
static Program programFor(const char *app,const char *state){
 Program result={0,0};
 if(!app)app="";
 const char *path=strrchr(app,'/');if(path)app=path+1;
 if(!strcasecmp(app,"claude-code"))app="claude";
 if(!strcasecmp(app,"codex-cli"))app="codex";
 if(!strcasecmp(app,"gemini-cli"))app="gemini";
 if(!strcasecmp(app,"pi-coding-agent")||!strcmp(app,"π"))app="pi";
 if(!strcasecmp(app,"nvim"))app="neovim";
 if(!strcasecmp(app,"python3"))app="python";
 for(size_t i=0;i<sizeof programNames/sizeof *programNames;i++)
  if(!strcasecmp(app,programNames[i])){result.icon=i;break;}
 if(!state)return result;
 if(!strcmp(state,"done"))result.state=1;
 else if(!strcmp(state,"blocked"))result.state=2;
 else if(!strcmp(state,"error"))result.state=3;
 else if(!strcmp(state,"working")||!strcmp(state,"running")||!strcmp(state,"in_progress"))result.state=4;
 return result;
}
static Program rowProgram(int i){
 return programs&&i>=0&&i<count?programs[i]:(Program){0,0};
}
static void drawProgram(u8*f,int x,int y,bool large,Program p,int bg){
 int side=large?21:15,sz=large?14:10;
 const u8*mask=large?programMask14[p.icon]:programMask10[p.icon];
 int pad=(side-sz)/2;
 panel(f,x,y,side,side,large?4:3,T(0xe1e3e7,0xf7f6f3),T(0xd0d5da,0xe2e1de));
 for(int j=0;j<sz;j++)for(int i=0;i<sz;i++){
  int a=mask[j*sz+i];if(a)pixel(f,x+pad+i,y+pad+j,0x151619,a);
 }
 if(p.state){
  static const int tint[]={0,0x36bc84,0xffac35,0xf55c57,0x409bff};
  int r=large?4:3,cx=x+side-2,cy=y+2;
  panel(f,cx-r-1,cy-r-1,2*r+2,2*r+2,-r-1,bg,bg);
  panel(f,cx-r,cy-r,2*r,2*r,-r,tint[p.state],tint[p.state]);
 }
}
