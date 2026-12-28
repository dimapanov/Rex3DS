// Create a server-owned shell. Only open the block identified in the response.
static void createShell(bool actions){
 bool first=menu==1;
 char name[145]={0},block[48]={0};
 stopOverview();
 if(!inputField(name,sizeof name,36,first?L("Название сессии","Session name"):L("Название терминала","Terminal name"))){
  viewMode=actions?1:0;dirty=true;return;
 }
 if(!name[strspn(name," \t\r\n")])name[0]=0;
 notifyUser(L("Создание...","Creating..."));dirty=true;draw();
 if(!first&&!attachRex(sid))goto failed;
 J *window=json_tokener_parse("{\"layout\":{\"block\":{\"flavor\":\"com.superlogical.terminal.shell\"}}}");
 if(!window)goto failed;
 J *args=window;
 if(first){
  args=json_object_new_object();
  J *windows=json_object_new_array();
  json_object_array_add(windows,window);
  json_object_object_add(args,"initial_windows",windows);
  if(*name)strval(args,"label",name);
 }else{
  strval(args,"session_id",sid);
  if(*name){
   strval(window,"window_label",name);
   strval(json_object_object_get(json_object_object_get(window,"layout"),"block"),"label",name);
  }
 }
 J *reply=rpc(first?"session.create":"session.new_window",args);
 if(!reply)goto failed;
 J *created=reply;
 if(first){
  const char *id=field(reply,"session_id");
  if(!validId(id,"session:")){json_object_put(reply);goto failed;}
  strcpy(sid,id);filter[0]=0;sessionPage=0;
  strcpy(sessionName,*name?name:L("Новая сессия","New session"));
  J *arr=json_object_object_get(reply,"initial_windows");
  created=json_object_is_type(arr,json_type_array)?json_object_array_get_idx(arr,0):NULL;
 }
 J *blocks=created?json_object_object_get(created,"block_ids"):NULL;
 if(json_object_is_type(blocks,json_type_array)){
  const char *id=json_object_get_string(json_object_array_get_idx(blocks,0));
  if(id&&validId(id,"block:"))strcpy(block,id);
 }
 json_object_put(reply);
 loadMenu(2,0);
 for(int i=0;i<count;i++)if(!strcmp(ids[i],block)){openTerminal(i);return;}
 notifyUser(L("Создано. X обновит список","Created. X to reload"));return;
failed:
 // Never repeat a mutation when the reply might have been lost.
 strcpy(status,L("Нет подтверждения. X обновит список","Unconfirmed. X to reload"));
 notifyUser(status);dirty=true;
}
