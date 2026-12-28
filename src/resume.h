#pragma once
// Reuse a live control channel only after a read-only round trip.
// Runs on the UI thread after all previous workers have joined.
static bool waitForWifi(void){
 if(R_FAILED(acInit()))return true; // The service may be unavailable in homebrew.
 bool ok=true;
 u64 until=osGetTime()+6000;
 for(;;){
  u32 state=0;
  if(R_FAILED(ACU_GetStatus(&state))||state==3||osGetTime()>=until)break;
  if(loginBack()){ok=false;break;}
  svcSleepThread(80000000LL);
 }
 acExit();return ok;
}
static void resumeRex(void){
 int level=menu;
 char previous[48]={0};
 if(level==1&&count)strcpy(previous,ids[selected]);
 else if(level==0)strcpy(previous,target);
 else if(level==2&&count)strcpy(previous,ids[selected]);
 setup=viewMode=toolsPage=0;direct=padHelp=false;rowTouch=-1;
 finishJob(true);endWatch();
 suspendIO=false;
 bool interrupted=atomic_exchange(&droppedIO,false);
 if(level==0&&!parkDraft()){online=false;dirty=true;return;}
 u64 started=osGetTime();
 strcpy(status,L("Проверяю связь...","Checking connection..."));
 notifyUser(status);dirty=true;draw();
 if(!waitForWifi()||wake||aptShouldClose()){
  profiles(false);strcpy(status,L("Подключение отменено","Connection cancelled"));return;
 }
 // The response doubles as the refreshed menu, without a second round trip.
 int listLevel=level==1?1:2;
 J *reply=NULL;
 if(!interrupted&&node&&tunnel&&tlsStarted&&ts3ds_conn_is_open(tunnel)){
  if(listLevel==1)reply=timedRPC("session.list",NULL,1800);
  else if(*sid&&!strcmp(sid,attached))
   reply=timedRPC("session.list_blocks",sessionArg(sid),1800);
 }
 bool warm=reply&&json_object_is_type(json_object_object_get(reply,listLevel==1?"sessions":"blocks"),json_type_array);
 traceEvent("RESUME",warm?0:1,level,(int)(osGetTime()-started));
 if(wake||aptShouldClose()){if(reply)json_object_put(reply);return;}
 if(warm){
  int oldPage=page;
  clearRows();menu=listLevel;
  online=installRows(listLevel,oldPage,reply);dirty=true;toastEnd=0;
  strcpy(status,online?L("Готово","Done"):L("X для повтора","X to retry"));
  if(!online)return;
 }else if(reply)json_object_put(reply);
 if(!warm){
  profiles(false);
  if(!prefs.autoConnect||!*address||!registered){
   strcpy(status,L("A для подключения","Press A to connect"));return;
  }
  connectRex(false);
  if(!online||menu!=1)return;
 }
 if(level==1){
  for(int i=0;i<count;i++)if(!strcmp(ids[i],previous)){selectRow(i);break;}
  return;
 }
 if(!warm){
  int i=0;while(i<count&&strcmp(ids[i],sid))i++;
  if(i==count){notifyUser(L("Сессия закрыта","Session closed"));return;}
  selectRow(i);sessionPage=page;
 }
 if(!warm)loadMenu(2,level==0?terminalPage:0);
 if(!online){loadMenu(1,sessionPage);return;}
 for(int i=0;i<count;i++)if(!strcmp(ids[i],previous)){
  if(level==0)openTerminal(i);else selectRow(i);
  return;
 }
 if(level==0)notifyUser(L("Терминал закрыт","Terminal closed"));
}
