#pragma once
typedef struct DraftEntry {
 struct DraftEntry *next;
 char server[128],session[48],block[48],body[1024];
} DraftEntry;
static DraftEntry *drafts;
static bool selectPressed;
static DraftEntry **draftSlot(void){
 DraftEntry **p=&drafts;
 while(*p&&(strcmp((*p)->server,address)||strcmp((*p)->session,sid)||strcmp((*p)->block,target)))p=&(*p)->next;
 return p;
}
static bool parkDraft(void){
 if(!draft[0])return true;
 DraftEntry **p=draftSlot();
 if(!*p)*p=calloc(1,sizeof **p);
 if(!*p){strcpy(status,L("Нет памяти для черновика","No memory for draft"));return false;}
 strcpy((*p)->server,address);strcpy((*p)->session,sid);strcpy((*p)->block,target);strcpy((*p)->body,draft);
 erase(draft,sizeof draft);return true;
}
static void restoreDraft(void){
 DraftEntry **p=draftSlot(),*item=*p;
 if(!item)return;
 strcpy(draft,item->body);*p=item->next;erase(item,sizeof *item);free(item);
}
static void clearDrafts(void){
 while(drafts){DraftEntry *tmp=drafts;drafts=tmp->next;erase(tmp,sizeof *tmp);free(tmp);}
}
static void openTerminal(int index){
 endWatch();selectRow(index);terminalPage=page;
 strcpy(target,ids[selected]);restoreDraft();
 snprintf(panelTitle,sizeof panelTitle,"%.78s / %.67s",sessionName,names[selected]);
 online=false;toastEnd=0;menu=0;pan=scroll=0;caretRow=caretCol=-1;
 direct=padHelp=false;selectPressed=false;
 strcpy(output,L("Rex3DS\nПодключение...","Rex3DS\nConnecting..."));
 strcpy(status,L("Открываю терминал...","Opening terminal..."));
 beginWatch();dirty=true;
}
static void quickSwitch(int delta){
 if(count<2){notifyUser(L("В сессии одно окно","Only one terminal"));return;}
 if(!parkDraft())return;
 openTerminal((selected+count+delta)%count);
 char info[96];snprintf(info,sizeof info,"%d/%d   %.68s",selected+1,count,names[selected]);notifyUser(info);
}
