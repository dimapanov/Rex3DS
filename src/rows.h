static void clearRows(void){
 free(programs);programs=NULL;free(names);free(ids);names=NULL;ids=NULL;
 selected=page=count=total=0;
}
static void selectRow(int index){
 if(!count)return;
 if(index<0)index=0;
 if(index>=count)index=count-1;
 if(index!=selected){
  if(menu==1||index/4!=selected/4)resetOverview();
  selected=index;dirty=true;
 }
 if(selected<page)page=selected;
 if(selected>=page+5)page=selected-4;
 if(page>count-5)page=count>5?count-5:0;
}
static bool installRows(int level,int number,J *root){
 if(!root)return false;
 J *rows=json_object_object_get(root,level==1?"sessions":"blocks");
 if(!rows||!json_object_is_type(rows,json_type_array)){json_object_put(root);return false;}
 int n=json_object_array_length(rows);
 if(n){
  if(level==2)programs=calloc(n,sizeof *programs);
  names=calloc(n,sizeof *names);ids=calloc(n,sizeof *ids);
  if(!names||!ids){clearRows();json_object_put(root);return false;}
 }
 for(int fav=level==1?1:0;fav>=0;fav--)for(int i=0;i<n;i++){
  J *v=json_object_array_get_idx(rows,i);
  const char *id=field(v,level==1?"session_id":"block_id");
  if(!validId(id,level==1?"session:":"block:"))continue;
  if(level==2&&strcmp(field(v,"creator_name"),"com.superlogical.terminal"))continue;
  const char *name=field(v,"label");if(!*name)name=id;
  if(level==1&&((starIndex(id)>=0)!=fav||(*filter&&!strstr(name,filter))))continue;
  strcpy(ids[count],id);
  if(level==1)snprintf(names[count],160,"%s%.150s",fav?"* ":"",name);
  else{
   if(name==id)snprintf(names[count],160,"Terminal %d",count+1);
   else snprintf(names[count],160,"%.150s",name);
  }
  count++;
 }
 json_object_put(root);total=count;
 page=number;selectRow(number);return true;
}
static bool listRows(int level,int number){
 if(level==2&&!attachRex(sid))return false;
 if(level==1&&attached[0]){succeeded(rpc("session.detach",sessionArg(attached)));attached[0]=0;}
 J *root=level==1?rpc("session.list",NULL):rpc("session.list_blocks",sessionArg(sid));
 return installRows(level,number,root);
}
