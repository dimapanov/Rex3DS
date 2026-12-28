#pragma once
#include "quirc.h"
// The dotted Rex mark can defeat finder detection. Resample an upright,
// centred code in the reticle, then let quirc check the grid and payload.
static int gridDecode(const unsigned char *p,struct quirc_code *c,struct quirc_data *d){
 int lo=255,hi=0;
 for(int y=16;y<224;y+=2)for(int x=96;x<304;x+=2){
  int v=p[y*400+x];if(v<lo)lo=v;if(v>hi)hi=v;
 }
 if(hi-lo<48)return 0;
 int cut=(lo+hi)/2,x0=400,x1=0,y0=240,y1=0;
 int cols[400]={0},rows[240]={0};
 for(int y=16;y<224;y++)for(int x=96;x<304;x++){
  if(p[y*400+x]<cut){cols[x]++;rows[y]++;}
 }
 for(int x=96;x<304;x++)if(cols[x]>=7){if(x<x0)x0=x;x1=x;}
 for(int y=16;y<224;y++)if(rows[y]>=7){if(y<y0)y0=y;y1=y;}
 int w=x1-x0+1,h=y1-y0+1;
 if(w<90||h<90||abs(w-h)>20)return 0;
 int sizes[]={33,37,29,41,45,49,25,53,57};
 for(int k=0;k<9;k++){
  int n=sizes[k];
  for(int m=0;m<3;m++){
   int shift=m==1?1:m==2?-1:0;
   memset(c,0,sizeof *c);c->size=n;
   for(int j=0;j<n;j++)for(int i=0;i<n;i++){
    int x=x0-shift+((2*i+1)*(w+2*shift))/(2*n);
    int y=y0-shift+((2*j+1)*(h+2*shift))/(2*n);
    int a=y*400+x;
    int val=(4*p[a]+p[a-1]+p[a+1]+p[a-400]+p[a+400])/8;
    int idx=j*n+i;
    if(val<cut)c->cell_bitmap[idx>>3]|=1<<(idx%8);
   }
   if(!quirc_decode(c,d))return 1;
  }
 }
 return 0;
}

#include "quirc_internal.h"
// Rounded finder patterns can shift quirc's estimated corners. Reconstruct
// a square lattice from the three solid centre marks for angled displays.
static int tiltedQR(struct quirc *q,const unsigned char *p,struct quirc_code *c,struct quirc_data *d){
 if(q->num_capstones<3||q->num_capstones>8)return 0;
 int lo=255,hi=0;
 for(int y=16;y<224;y+=2)for(int x=96;x<304;x+=2){
  int v=p[y*400+x];if(v<lo)lo=v;if(v>hi)hi=v;
 }
 if(hi-lo<32)return 0;
 int cut=(lo+hi)/2,xx[8],yy[8],n=0;
 for(int k=0;k<q->num_capstones;k++){
  int x=q->capstones[k].center.x,y=q->capstones[k].center.y;
  if(x<12||x>=388||y<12||y>=228||p[y*400+x]>=cut)continue;
  int a=x,b=x,u=y,v=y;
  while(a>x-12&&p[y*400+a-1]<cut)a--;
  while(b<x+12&&p[y*400+b+1]<cut)b++;
  while(u>y-12&&p[(u-1)*400+x]<cut)u--;
  while(v<y+12&&p[(v+1)*400+x]<cut)v++;
  if(b-a<5||v-u<5)continue;
  xx[n]=(a+b)*128;yy[n++]=(u+v)*128;
 }
 int sizes[]={33,37,29,41,45,49,25,53,57},tries=0;
 for(int a=0;a<n;a++)for(int b=0;b<n;b++)for(int e=0;e<n;e++){
  int dx=xx[b]-xx[a],dy=yy[b]-yy[a],ex=xx[e]-xx[a],ey=yy[e]-yy[a];
  if(dx<60*256||ey<60*256||abs(dy)>dx/2||abs(ex)>ey/2||abs(dx-ey)>24*256||abs(dy+ex)>18*256)continue;
  if(++tries>3)return 0;
  for(int z=0;z<9;z++){
   int m=sizes[z],step=m-7;
   int ax=dx/step,ay=dy/step,bx=ex/step,by=ey/step;
   for(int t=0;t<3;t++){
    int threshold=cut+(hi-lo)*t/10;
    memset(c,0,sizeof *c);c->size=m;
    for(int j=0;j<m;j++)for(int i=0;i<m;i++){
     int x=(xx[a]+(i-3)*ax+(j-3)*bx+128)>>8;
     int y=(yy[a]+(i-3)*ay+(j-3)*by+128)>>8;
     if(x<1||x>=399||y<1||y>=239)continue;
     int h=y*400+x,idx=j*m+i;
     if(4*p[h]+p[h-1]+p[h+1]+p[h-400]+p[h+400]<8*threshold)
      c->cell_bitmap[idx>>3]|=1<<(idx%8);
    }
    if(!quirc_decode(c,d))return 1;
   }
  }
 }
 return 0;
}
