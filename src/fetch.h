#pragma once
static atomic_bool previewDone;
static Thread previewThread;
static Overview pendingOverview;
static char previewSession[48],previewIDs[4][48];
static int requestedMenu,visibleStart,visibleCount;
static Program visibleIcons[5];
static bool wantImages;
static u64 previewAt;
static void fetchOverview(void *unused){
 Overview *v=&pendingOverview;
 LightLock_Lock(&wire);
 if(requestedMenu==1){
  J *doc=attachRex(previewSession)?rpc("session.list_blocks",sessionArg(previewSession)):NULL;
  J *list=doc?json_object_object_get(doc,"blocks"):NULL;
  if(!list||!json_object_is_type(list,json_type_array))v->failed=true;
  else for(size_t i=0;i<json_object_array_length(list);i++){
   J *obj=json_object_array_get_idx(list,i);
   const char *id=field(obj,"block_id");
   if(!validId(id,"block:")||strcmp(field(obj,"creator_name"),"com.superlogical.terminal"))continue;
   if(v->total++>=4)continue;
   int k=v->n++;
   strcpy(previewIDs[k],id);
   const char *name=field(obj,"label");
   snprintf(v->title[k],160,"%.140s",*name?name:"Terminal");
  }
  if(doc)json_object_put(doc);
 }
 for(int i=0;i<v->n&&!previewCancel;i++){
  v->icons[i]=queryProgram(previewSession,previewIDs[i]);
  if(!wantImages||previewCancel)continue;
  char *p=v->body[i];
  v->ready[i]=snapshot(previewSession,previewIDs[i],p,PREVIEW_BYTES);
  if(!v->ready[i])continue;
  size_t len=strlen(p);
  for(size_t j=0;j<len;j++)if(p[j]=='\r')p[j]=' ';
  while(len&&(p[len-1]=='\n'||p[len-1]==' '))p[--len]=0;
  int r,c;char *esc=strrchr(p,27);
  if(esc&&len&&p[len-1]=='H'&&sscanf(esc,"\033[%6d;%6dH",&r,&c)==2)*esc=0;
 }
 // The lower screen may straddle two groups of four. Row storage is
 // immutable until stopOverview joins this thread before any list reload.
 for(int i=0;i<visibleCount&&!previewCancel;i++){
  int j=visibleStart+i-v->first;
  visibleIcons[i]=j>=0&&j<v->n?v->icons[j]:queryProgram(previewSession,ids[visibleStart+i]);
 }
 LightLock_Unlock(&wire);previewDone=true;
}
static void releaseOverview(void){
 if(previewThread){waitWorker(previewThread);threadFree(previewThread);previewThread=NULL;}
}
static void resetOverview(void){
 previewCancel=true;previewAt=osGetTime()+280;
 memset(&overview,0,sizeof overview);overview.n=-1;dirty=true;
}
static void stopOverview(void){
 resetOverview();releaseOverview();erase(&pendingOverview,sizeof pendingOverview);
}
static void tickOverview(void){
 if(previewThread&&previewDone){
  releaseOverview();
  if(!previewCancel){
   overview=pendingOverview;dirty=true;
   if(programs&&requestedMenu==2){
    for(int k=0;k<overview.n;k++)programs[overview.first+k]=overview.icons[k];
    for(int i=0;i<visibleCount;i++)programs[visibleStart+i]=visibleIcons[i];
   }
   previewAt=osGetTime()+((requestedMenu==2&&page!=visibleStart)?280:12000);
  }
 }
 if(previewThread||!online||!count||viewMode||osGetTime()<previewAt)return;
 requestedMenu=menu;wantImages=prefs.previews;
 visibleStart=page;visibleCount=menu==2?(count-page<5?count-page:5):0;
 memset(&pendingOverview,0,sizeof pendingOverview);
 strcpy(previewSession,menu==1?ids[selected]:sid);
 if(menu==2){
  int base=selected/4*4;
  pendingOverview.first=base;pendingOverview.total=count;
  for(int k=base;k<count&&k<base+4;k++)strcpy(previewIDs[pendingOverview.n++],ids[k]);
 }
 previewDone=previewCancel=false;
 previewThread=threadCreate(fetchOverview,NULL,131072,0x32,-2,false);
 if(!previewThread){overview.failed=true;dirty=true;previewAt=osGetTime()+6000;}
}
