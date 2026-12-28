#pragma once
// Read-only compatibility with the last Universal release. Never replace
// existing settings, or resurrect deleted credentials after migration.
static bool migrateFrom(const char *legacy){
 if(access(DIR ".migrated",F_OK)==0)return true;
 const char *names[]={"locale.bin","theme.bin","display.bin","sound.bin","debug.cfg","server.txt","zoom.bin","macros.bin","stars.bin","tailscale.state"};
 bool complete=true;
 for(unsigned i=0;i<sizeof(names)/sizeof(*names);i++){
  char src[112],dst[112],tmp[112];
  snprintf(src,sizeof src,"%s%s",legacy,names[i]);
  snprintf(dst,sizeof dst,DIR "%s",names[i]);
  snprintf(tmp,sizeof tmp,DIR ".migrate-%s",names[i]);
  if(access(dst,F_OK)==0||access(src,F_OK)!=0)continue;
  FILE *in=fopen(src,"rb");if(!in){complete=false;continue;}
  FILE *out=fopen(tmp,"wb");
  if(!out){fclose(in);complete=false;continue;}
  u8 block[512];size_t n;bool ok=true;
  while((n=fread(block,1,sizeof block,in))>0){
   if(fwrite(block,1,n,out)!=n){ok=false;break;}
  }
  erase(block,sizeof block);
  if(ferror(in))ok=false;
  fclose(in);if(fclose(out)!=0)ok=false;
  if(!ok||rename(tmp,dst)!=0){remove(tmp);complete=false;}
 }
 return complete;
}
static bool migrateSettings(void){
 if(access(DIR ".migrated",F_OK)==0)return true;
 bool complete=migrateFrom("sdmc:/3ds/RexDS/")&&migrateFrom("sdmc:/3ds/RexPad-Universal/");
 if(complete){FILE *mark=fopen(DIR ".migrated","w");if(mark){fputc(1,mark);fclose(mark);}}
 return complete;
}
