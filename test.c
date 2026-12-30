#include "voice.c"
#include <assert.h>
int main(int argc,char**argv){
 Voice*s=create(NULL,NULL);
 char buf[8192];
 assert(get(s,"chain_params",buf,sizeof buf)>0);
 assert(get(s,"ui_hierarchy",buf,sizeof buf)>0);
 assert(get(s,"matrix",buf,sizeof buf)==256);
 set(s,"row","16");set(s,"column","16");set(s,"pin","2");assert(s->pins[255]==2);
 set(s,"matrix",buf);assert(!s->pins[255]);
 for(int i=0;i<5;i++){preset(s,i);int n=get(s,"state",buf,sizeof buf);assert(n>0);set(s,"pin","3");set(s,"state",buf);char b2[1024];assert(get(s,"state",b2,sizeof b2)==n&&!strcmp(buf,b2));}
 preset(s,801);
 for(int i=1;i+1<argc;i+=2)set(s,argv[i],argv[i+1]);
 int16_t b[256];
 midi(s,(uint8_t[]){144,60,100},3,0);
 for(int i=0;i<110250;i+=128){
  if(i==66176)midi(s,(uint8_t[]){128,60,0},3,0);
  int n=110250-i<128?110250-i:128;
  render(s,b,n);assert(isfinite(s->low));fwrite(b,4,n,stdout);
 }
 set(s,"panic","1");render(s,b,128);
 for(int i=0;i<256;i++)assert(b[i]==0);
 free(s);
}
