#import <Foundation/Foundation.h>
#include "tinyasr.h"
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <signal.h>
#include <math.h>
#include <sys/resource.h>
static void secureErase(void*p,size_t n){volatile unsigned char*v=p;while(n--)*v++=0;}
static tinyasr_models *model;
static char secret[65];
static bool readAll(int fd, void *p,size_t n) {
 while(n){ssize_t k=read(fd,p,n);if(k<=0)return false;p=(char*)p+k;n-=k;}return true;
}
static void drain(tinyasr_file*f,NSMutableArray *text){
 const char*part;
 while((part=tinyasr_file_next(f))){
  id list=[NSJSONSerialization JSONObjectWithData:[NSData dataWithBytes:part length:strlen(part)] options:0 error:nil];
  if([list isKindOfClass:NSArray.class])for(NSDictionary *item in list){
   NSString *s=item[@"text"];if(s.length)[text addObject:s];
  }
 }
}
static NSString *recognize(int16_t *raw,int n,const char*lang){
 int num=(int)((double)n*16000/16364.479);
 float *pcm=calloc(num+8000,sizeof(float));if(!pcm)return nil;
 double mean=0,peak=0;
 for(int i=0;i<n;i++)mean+=raw[i];mean/=n;
 for(int i=0;i<n;i++)peak=fmax(peak,fabs(raw[i]-mean));
 if(peak<90){free(pcm);return @"";}
 double gain=fmin(12.,26000/peak)/32768.;
 for(int i=0;i<num;i++){
  double pos=i*16364.479/16000.;int j=(int)pos;double t=pos-j;
  pcm[i+2400]=(raw[j]*(1-t)+raw[MIN(j+1,n-1)]*t-mean)*gain;
 }
 char err[256]={0};
 tinyasr_file*f=tinyasr_file_new(model,lang,4,err,sizeof err);
 if(!f){free(pcm);return nil;}
 NSMutableArray*parts=[NSMutableArray array];
 for(int i=0;i<num+8000;i+=3200){
  tinyasr_file_push(f,pcm+i,MIN(3200,num+8000-i));drain(f,parts);
 }
 tinyasr_file_finish(f);drain(f,parts);tinyasr_file_free(f);
 secureErase(pcm,(num+8000)*sizeof(float));free(pcm);
 NSString *s=[parts componentsJoinedByString:@" "];
 return [[[s componentsSeparatedByCharactersInSet:NSCharacterSet.controlCharacterSet] componentsJoinedByString:@" "] stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
}
static void serve(int fd){
 struct timeval t={.tv_sec=5};setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&t,sizeof t);setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&t,sizeof t);
 uint8_t h[74];
 if(!readAll(fd,h,sizeof h)||memcmp(h,"RDS1",4)||timingsafe_bcmp(secret,h+4,64))return;
 const char*lang=h[68]=='r'&&h[69]=='u'?"ru":h[68]=='e'&&h[69]=='n'?"en":NULL;
 uint32_t size;memcpy(&size,h+70,4);size=ntohl(size);
 if(!lang||size<6400||size>524288||(size&1))return;
 int16_t *pcm=calloc(size,1);if(!pcm)return;
 if(readAll(fd,pcm,size)){
  NSString*text=recognize(pcm,size/2,lang);
  const char *s=text.UTF8String;size_t len=s?strlen(s):0;
  uint32_t out=htonl(!s?0xffffffff:len>1023?0xfffffffe:(uint32_t)len);
  if(write(fd,&out,4)==4&&len&&len<=1023)write(fd,s,len);
 }
 secureErase(pcm,size);free(pcm);
}
int main(int argc,char**argv){@autoreleasepool{
 struct rlimit zero={0,0};setrlimit(RLIMIT_CORE,&zero);
 if(argc!=2)return 2;
 NSString *dir=[[[NSProcessInfo processInfo] arguments][0] stringByDeletingLastPathComponent];
 if(chdir(dir.fileSystemRepresentation))return 3;
 FILE*f=fopen(argv[1],"r");char host[32]={0};
 if(!f||fscanf(f,"%31s %64[0-9a-f]",host,secret)!=2||strlen(secret)!=64)return 4;
 fclose(f);
 struct sockaddr_in addr={.sin_family=AF_INET,.sin_port=htons(34826)};
 if(inet_pton(AF_INET,host,&addr.sin_addr)!=1||(ntohl(addr.sin_addr.s_addr)&0xffc00000)!=0x64400000)return 5;
 signal(SIGPIPE,SIG_IGN);int sock=socket(AF_INET,SOCK_STREAM,0),one=1;
 setsockopt(sock,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one);
 if(bind(sock,(struct sockaddr*)&addr,sizeof addr)||listen(sock,4))return 6;
 char err[512]={0};model=tinyasr_load_file("en-ru-uk.tzf","vad.onnx",err,sizeof err);
 if(!model){fprintf(stderr,"Model unavailable: %s\n",err);return 7;}
 tinyasr_set_threads(model,3);
 for(;;){@autoreleasepool{
  int fd=accept(sock,NULL,NULL);if(fd<0)continue;
  serve(fd);close(fd);
 }}
}}
