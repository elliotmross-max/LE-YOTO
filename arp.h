// Physical notes -> latch -> optional clocked note generator -> voice allocator.
// The latched chord stores key order and velocities even when ARP is off.
static double (*beat_query)(void);
static float (*tempo_query)(void);
static const int perfMax[]={1,1,4,5,4,10,10};
static void emit_note(Engine*e,int key,int vel){
 uint8_t m[3]={vel?144:128,(uint8_t)key,(uint8_t)vel};
 dispatch(e,m,3,0);
}
static void step_off(Engine*e){
 if(e->sounding)emit_note(e,e->sounding-1,0);
 e->sounding=e->untilOff=0;
}
static void rewind_arp(Engine*e){
 step_off(e);e->clockLive=0;e->stepIndex=e->untilStep=0;e->residue=0;
}
static void remove_key(Engine*e,int key){
 for(int j=0;j<e->size;j++)if(e->chord[j]==key){
  memmove(e->chord+j,e->chord+j+1,e->size-j-1);e->size--;return;
 }
}
static void forget_chord(Engine*e){
 if(e->main.p[ARP])rewind_arp(e);
 else for(int i=0;i<e->size;i++)emit_note(e,e->chord[i],0);
 e->size=0;
}
static void midi(void*v,const uint8_t*m,int n,int src){
 Engine*e=v;
 if(n<3||m[1]>127||m[2]>127)return;
 int cmd=m[0]&240,key=m[1],on=cmd==144&&m[2];
 if(cmd==176&&(key==120||key==123)){silence(e);return;}
 if(cmd!=128&&cmd!=144)return;
 if(on){
  if(!e->pressed&&e->main.p[LATCH])forget_chord(e);
  if(!e->down[key])e->pressed++;
  e->down[key]=1;remove_key(e,key);
  e->chord[e->size++]=key;e->vel[key]=m[2];
  if(!e->main.p[ARP])emit_note(e,key,m[2]);
 }else if(e->down[key]){
  e->down[key]=0;e->pressed--;
  if(!e->main.p[LATCH]){
   remove_key(e,key);
   if(!e->main.p[ARP])emit_note(e,key,0);
   if(!e->size)rewind_arp(e);
  }
 }
}
static void performance_set(Engine*e,int i,float value,const char*text){
 float*p=e->main.p;
 const char*labels[][6]={{"Off","On"},{"Off","On"},{"Up","Down","Up down","Played","Random"},{"1/4","1/8","1/8T","1/16","1/16T","1/32"}};
 if(i<=RATE)for(int j=0;j<=perfMax[i-LATCH];j++)if(!strcmp(labels[i-LATCH][j],text))value=j;
 value=clamp(value,i==OCTAVES?1:0,perfMax[i-LATCH]);
 if(i<=OCTAVES)value=roundf(value);
 if(p[i]==value)return;
 p[i]=value;
 if(i==ARP){
  rewind_arp(e);
  for(int j=0;j<e->size;j++){
   int key=e->chord[j];emit_note(e,key,value?0:e->vel[key]);
  }
 }
 if(i==LATCH&&!value){
  for(int j=e->size-1;j>=0;j--){
   int key=e->chord[j];
   if(!e->down[key]){remove_key(e,key);if(!p[ARP])emit_note(e,key,0);}
  }
  if(!e->size)rewind_arp(e);
 }
}
static void arp_tick(Engine*e,float bpm,int accent,int skip){
 float*p=e->main.p;
 int mode=p[ORDER],count=0,keys[512],vel[512];
 uint8_t notes[128];memcpy(notes,e->chord,e->size);
 if(mode!=3)for(int i=1;i<e->size;i++){
  int k=notes[i],j=i;
  while(j&&notes[j-1]>k){notes[j]=notes[j-1];j--;}notes[j]=k;
 }
 for(int o=0;o<(int)p[OCTAVES];o++)for(int j=0;j<e->size;j++){
  int k=notes[j]+12*o;if(k>127)continue;
  keys[count]=k;vel[count++]=e->vel[notes[j]];
 }
 if(!count){e->untilStep=128;return;}
 unsigned pos=e->stepIndex;e->stepIndex+=skip;
 int j=pos%count;
 if(mode==1)j=count-1-j;
 if(mode==2&&count>1){j=pos%(2*count-2);if(j>=count)j=2*count-2-j;}
 if(mode==4){e->random=1664525u*e->random+1013904223u;j=(e->random>>8)%count;}
 step_off(e);
 emit_note(e,keys[j],accent?(vel[j]>95?127:vel[j]+32):vel[j]);e->sounding=1+keys[j];
 static const double beats[]={1,.5,1./3,.25,1./6,.125};
 double period=SR*60./bpm*beats[(int)p[RATE]]*(1+(pos&1?-.04:.04)*p[SWING])+e->residue;
 e->untilStep=(int)period;e->residue=period-e->untilStep;
 e->untilOff=(int)(e->untilStep*(.05+.09*p[GATE]));
}
#include "rhythm.h"
static void render(void*v,int16_t*out,int n){
 Engine*e=v;
 if(!e->main.p[ARP]||!e->size){audio_block(v,out,n);return;}
 float bpm=tempo_query?tempo_query():120;
 if(!isfinite(bpm)||bpm<10||bpm>999)bpm=120;
 if(e->main.p[CLOCK]){locked(e,out,n,bpm);return;}
 while(n>0){
  if(!e->untilStep)arp_tick(e,bpm,0,1);
  int len=n<e->untilStep?n:e->untilStep;
  if(e->untilOff&&len>e->untilOff)len=e->untilOff;
  audio_block(e,out,len);
  if(e->untilOff){e->untilOff-=len;if(!e->untilOff)step_off(e);}
  e->untilStep-=len;n-=len;out+=2*len;
 }
}
