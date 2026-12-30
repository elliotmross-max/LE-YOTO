#include "voice.c"
#include <assert.h>
static double beat;
static double clock_read(void){return beat;}
static float tempo(void){return 120;}
static void key(Engine*e,int k,int on){midi(e,(uint8_t[]){144,k,on?95:0},3,0);}
static void play(Engine*e,int n,int writeOut){
 int16_t buf[256];
 while(n){
  int m=n<128?n:128;render(e,buf,m);n-=m;
  for(int i=0;i<2*m;i++)assert(abs(buf[i])<32767);
  if(writeOut)fwrite(buf,4,m,stdout);
  if(beat>=0)beat+=m/22050.;
 }
}
static void chord(Engine*e){
 int k[]={48,55,63,67};
 for(int j=0;j<4;j++)key(e,k[j],1);
 for(int j=0;j<4;j++)key(e,k[j],0);
}
int main(void){
 host_api_v1_t h={.get_bpm=tempo,.get_beat_position=clock_read};
 move_plugin_init_v2(&h);Engine*e=create(NULL,NULL);
 char state[512],old[512];
 set(e,"preset","801");get(e,"state",state,512);
 strcpy(old,state);old[1]='4';memmove(old+285,state+285+2*(COUNT-HEAT),129);
 set(e,"power","9");set(e,"state",old);
 assert(e->main.p[POWER]==0&&e->main.p[MASTER]==5&&e->main.p[OCTAVES]==1);
 set(e,"latch","On");chord(e);assert(e->size==4&&e->pressed==0&&e->main.gate);
 set(e,"arp","On");play(e,1,0);assert(e->main.note==48);
 play(e,5513,0);assert(e->main.note==55);
 set(e,"arp","Off");assert(e->main.gate&&e->main.note==67);
 key(e,62,1);key(e,62,0);assert(e->size==1);
 set(e,"latch","Off");assert(!e->size&&!e->main.gate);
 for(int meet=0;meet<4;meet++){
  silence(e);beat=0;set(e,"latch","On");set(e,"arp","On");set(e,"clock","Weave");set(e,"meter","7/8");set(e,"meet",(const char*[]){"Merge","Hollow","Accent","Only"}[meet]);
  chord(e);play(e,77175,0);
  assert((e->stepIndex==(int[]){6,5,6,1}[meet]));
  beat=-1;play(e,128,0);assert(!e->sounding&&e->size==4);
  beat=0;play(e,128,0);assert(e->stepIndex==(meet==1?0:1));
 }
 silence(e);set(e,"meet","Merge");set(e,"clock","Move");beat=0;chord(e);play(e,88200,0);assert(e->stepIndex==16);
 set(e,"offset","-9");set(e,"walk","-3");set(e,"cabinet","Studio");
 get(e,"state",state,512);set(e,"offset","0");set(e,"state",state);get(e,"state",old,512);
 assert(!strcmp(state,old)&&e->main.p[OFFSET]==-9);
 for(int pass=0;pass<2;pass++){
  free(e);e=create(NULL,NULL);set(e,"preset","803");set(e,"latch","On");set(e,"arp","On");set(e,"clock","Weave");set(e,"meter","7/8");
  set(e,"pulse_a","5");set(e,"pulse_b","3");set(e,"offset","2");set(e,"walk","1");set(e,"stride","2");set(e,"decay","1.5");set(e,"attack","0");
  if(pass){
   set(e,"heat","4");set(e,"tracking","3");set(e,"poles","6");set(e,"cell","3");set(e,"ota","2");set(e,"triode","5");
   set(e,"power","5");set(e,"sag","4");set(e,"iron","5");set(e,"presence","6");set(e,"cabinet","Open back");
   set(e,"mic","3");set(e,"distance","4");set(e,"room","5");set(e,"tank","4");set(e,"tape","3");
  }
  beat=0;chord(e);play(e,154350,1);set(e,"latch","Off");play(e,22050,1);
 }
 for(int i=HEAT;i<COUNT;i++)set(e,keys[i],"10");
 set(e,"voices","POLY");set(e,"arp","Off");chord(e);
 play(e,44100,0);assert(isfinite(e->charge)&&isfinite(e->cab[0][2]));
 free(e);
}
