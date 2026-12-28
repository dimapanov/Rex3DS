#pragma once
#include <ts3ds.h>
#include <stdatomic.h>
#define TS_FILE "sdmc:/3ds/Rex3DS/tailscale.state"
static ts3ds *node;
static ts3ds_conn *tunnel;
static atomic_int route;
static const char *routeName(void){
 switch(atomic_load(&route)){
 case 1:return "Direct";
 case 2:return "DERP";
 case 3:return "Peer Relay";
 default:return "Tailscale";
 }
}
static void routeEvent(void *ctx,int level,const char *msg){
 if(!msg)return;
 const char *p=strstr(msg,"Selected Tailscale path: ");
 if(!p)return;
 p+=strlen("Selected Tailscale path: ");
 if(!strncmp(p,"direct",6))route=1;
 else if(!strncmp(p,"DERP",4))route=2;
 else if(!strncmp(p,"peer-relay",10))route=3;
}
static void dropTunnel(void){
 if(tunnel){ts3ds_conn_close(tunnel);tunnel=NULL;}
 if(node){ts3ds_close(node);node=NULL;}
 route=0;
}
static int networkProgress(int stage);
static int browserLogin(const char *url);
static int startNode(char *key){
 ts3ds_config cfg;
 ts3ds_config_init(&cfg);
 cfg.hostname="rex3ds";
 cfg.state_path=TS_FILE;
 cfg.auth_key=(key&&*key)?key:NULL;
 cfg.log=routeEvent;
 if(!key)cfg.browser_login=browserLogin;
 cfg.path_policy=TS3DS_PATH_AUTO;
 cfg.progress=networkProgress;
 cfg.connect_timeout_ms=15000;
 node=ts3ds_new(&cfg);
 if(key)erase(key,strlen(key));
 if(!node)return TS3DS_ERR_STATE;
 int rc=ts3ds_up(node);
 if(rc!=TS3DS_OK)dropTunnel();
 return rc;
}
