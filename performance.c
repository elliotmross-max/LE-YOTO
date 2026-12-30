#include "voice.c"
#include <assert.h>
static int16_t buf[256];
static void key(Engine*e,int n,int vel){midi(e,(uint8_t[]){144,n,vel},3,0);}
int main(){
 Engine*e=create(NULL,NULL);Voice*s=&e->main;
 char state[512],again[512];
 for(int m=0;m<4;m++){
  set(e,"voices",(const char*[]){"MONO","DUO","PARA","POLY"}[m]);
  set(e,"preset","801");assert(s->p[VOICES]==m);
  for(int i=0;i<9;i++)key(e,48+i,96);
  render(e,buf,128);
  if(m==0)assert(s->note==56);
  if(m==2)assert(s->pn==8&&s->gate);
  if(m==1||m==3){
   int n=0;for(int i=0;i<8;i++)if(e->age[i]){n++;assert(e->voices[i].note!=48);}
   assert(n==(m==1?2:8));
  }
  key(e,56,0);if(m==0||m==2)assert(s->note==55&&s->gate);
  for(int j=48;j<56;j++)key(e,j,0);
  for(int j=0;j<500;j++)render(e,buf,128);
  for(int j=0;j<256;j++)assert(buf[j]==0);
  set(e,"panic","1");
 }
 set(e,"voices","0");
 for(int j=0;j<3;j++)for(int w=1;w<=65;w++){
  set(e,"preset","801");s->p[SINE]=0;s->p[SINE+j*4]=5;s->p[WAVE1+j]=w;
  key(e,60,100);int peak=0;
  for(int t=0;t<50;t++){render(e,buf,128);for(int k=0;k<256;k++)if(abs(buf[k])>peak)peak=abs(buf[k]);}
  assert(peak>100);silence(e);
 }
 set(e,"preset","801");set(e,"voices","POLY");
 set(e,"wave1","11");set(e,"rotary","7");set(e,"tape","5");set(e,"tank","8");set(e,"drive","3");set(e,"scanner","Both");
 assert(get(e,"state",state,512)>0);set(e,"state",state);get(e,"state",again,512);assert(!strcmp(state,again));
 assert(s->p[VOICES]==3&&s->p[SCANNER]==3);
 int notes[]={45,52,57,60,64,67,71,76};
 int stereo=0,tail=0;
 for(int j=0;j<1900;j++){
  if(j<800&&j%100==0)key(e,notes[j/100],91);
  if(j==850)set(e,"speed","Fast");
  if(j==1200)for(int i=0;i<8;i++)key(e,notes[i],0);
  render(e,buf,128);
  for(int k=0;k<256;k+=2){stereo+=buf[k]!=buf[k+1];if(j>1400&&buf[k])tail++;assert(abs(buf[k])<32767);}
  fwrite(buf,2,256,stdout);
 }
 assert(stereo&&tail);silence(e);render(e,buf,128);for(int i=0;i<256;i++)assert(!buf[i]);
 free(e);
}
