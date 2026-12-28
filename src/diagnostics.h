#pragma once
#include <fcntl.h>
#define BASE "sdmc:/3ds/Rex3DS/"
static int telemetry=-1;
static struct sockaddr_in receiver;
static unsigned serial;
static unsigned long long expires;
static char tag[17];
static void traceEvent(const char *event,unsigned result,int a,int b){
 if(telemetry<0)return;
 char data[160];
 unsigned long long now=osGetTime();
 if(now>=expires){close(telemetry);telemetry=-1;return;}
 int n=snprintf(data,sizeof data,"RP11 %s %u %llu %s %08X %d %d",tag,++serial,now,event,result,a,b);
 if(n>0&&n<(int)sizeof data)
  sendto(telemetry,data,n,0,(struct sockaddr*)&receiver,sizeof receiver);
}
static void debugOff(void){
 traceEvent("END",0,0,0);
 if(telemetry>=0)close(telemetry);
 telemetry=-1;
}
static bool debugOn(void){
 char host[32]={0};
 FILE *f=fopen(BASE "debug.cfg","r");
 if(!f)return false;
 int n=fscanf(f,"%31s %16[0-9a-f]",host,tag);fclose(f);
 if(n!=2||strlen(tag)!=16||inet_pton(AF_INET,host,&receiver.sin_addr)!=1)return false;
 u32 ip=ntohl(receiver.sin_addr.s_addr);
 if((ip>>24)!=10&&(ip>>16)!=0xc0a8&&(ip>>20)!=0xac1)return false;
 receiver.sin_family=AF_INET;receiver.sin_port=htons(34825);
 telemetry=socket(AF_INET,SOCK_DGRAM,0);
 if(telemetry<0)return false;
 if(fcntl(telemetry,F_SETFL,O_NONBLOCK)<0){debugOff();return false;}
 expires=osGetTime()+30*60*1000;
 serial=0;traceEvent("BEGIN",0,1,1);return true;
}
static u32 perfFrames,perfMax,perfTotal;
static void perfSample(int latency){
 static u64 last;
 static unsigned rx,tx;
 if(telemetry<0)return;
 u64 now=osGetTime();
 if(now-last<10000)return;
 unsigned r=atomic_load(&rxTotal),t=atomic_load(&txTotal);
 if(last&&now-last<15000){
  struct mallinfo info=mallinfo();
  traceEvent("HEAP",0,info.uordblks/1024,linearSpaceFree()/1024);
  traceEvent("TRAFFIC",latency<0?0:latency,(int)(r-rx),(int)(t-tx));
  traceEvent("DRAW",perfFrames,perfFrames?perfTotal/perfFrames:0,perfMax);
 }
 rx=r;tx=t;last=now;perfFrames=perfTotal=perfMax=0;
}
static void heartbeat(int ui,int mode){
 static u64 last;static int previous=-1,view=-1;
 u64 now=osGetTime();
 if(telemetry<0)return;
 if(now-last>2000||ui!=previous||view!=mode){
  traceEvent("SCREEN",0,ui,mode);last=now;previous=ui;view=mode;
 }
}
