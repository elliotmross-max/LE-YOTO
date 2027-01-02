#include "plugin_api_v1.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "controls.h"
#ifdef PUBLIC_BANK
#include "public/waves.h"
#include "public/factory.h"
#else
#include "waves.h"
#include "factory.h"
#endif
#include "shapes.h"
#define SR 44100
#include "macros.h"
typedef struct {
 float p[COUNT],phase[3],motion,wand,layer,history[512],env,low,band,noise,tail[4096],velocity;
 unsigned rng,pos,timer;
 int note,gate,stage;
 unsigned char pins[256],route[256];
 int count,preset;
 float ladder[4],warm;
 float prev[14],gain[8];
 float smooth[COUNT],sg[8],pinsmooth[256],xy[2];
 int active,slots[8];
 int pn,notes[8];float phases[8][3],layers[8];
 float send[4]; // macro offsets: spring, tape, parallel, drive
 float scan,swell,pulse;Svf dark[2],focus[2];
} Voice;
typedef struct {
 int ready,timing;
 float sm[6],drive,boost,gp,a,za,k,comp,dark,fa,fr;
 float core[2],pre[2],last[2],side[2],air[2],tone[2],dc[2],xlo[2],xhi[2],big[2];
 float env[3],slow[3],want[3],gr[3],gain[3],open[2],dc2[2],limit,bq[2][2][2];
} Master;
typedef struct {
 Voice main,voices[8];
 unsigned age[8],serial,held[128],released[8];
 uint8_t velocity[128];
 float tape[65536],spring[4][4096],damping[4],lp[2],flutter,head,fx[8],allpass[4],last[2];
 float rotor[2][2][1024],scan[2][2048],angle[2],rpm[2],cross[2],lfo,rot[8];
 float board[MASTER-HEAT+5],charge,magnet[2],presenceLP[2],dc[2],flux[2];
 float cab[2][6],air[2][2048],cabMix[3],les[6];
 Master out;
 unsigned tick,tankTail,tapeTail;
 uint8_t down[128],chord[128],vel[128];
 int size,pressed,sounding,untilStep,untilOff;
 unsigned stepIndex,random;
 double residue,clockEnd;
 long long lastPulse[2];
 int clockLive;
} Engine;
static const float weight[]={0,1,.69f,.19f};
static void index_routes(Voice*s){
 s->count=0;
 for(int i=0;i<224;i++)if(s->pins[i])s->route[s->count++]=i;
}
static int cursor(Voice*s){return ((int)s->p[ROW]-1)*16+(int)s->p[COLUMN]-1;}
static const char *names[]={"Sine reference","Twin pulse","Low sweep","Ring pair","Spring triangle"};
static void preset(Voice*s,int id){
 if(id<0||id>=806)return;
 if(!s->active){memset(s,0,sizeof *s);s->rng=12345;s->note=60;}
 memset(s->pins,0,sizeof s->pins);
 s->preset=id;
 float transition=s->active?s->p[GLIDE]:defaults[GLIDE];memcpy(s->p,defaults,sizeof defaults);s->p[GLIDE]=transition;
 for(int i=0;i<8;i++)s->gain[i]=1;
 if(id<=800){
  const float*f=patches[id].v;
  memcpy(s->p,f,17*sizeof(float));
  s->p[VOLUME]=f[17];
  memcpy(s->p+ATTACK,f+18,6*sizeof(float));
  memcpy(s->pins,patches[id].pins,256);
  for(int j=0;j<5;j++)s->gain[j]=f[24+j]*.1f;
  s->gain[5]=.32f*powf(10,f[31]/20);
  s->gain[6]=f[32]*.1f;s->gain[7]=f[33]*.1f;
  index_routes(s);return;
 }
 id-=801;
 // D3-D7, I8-K8, D10, A12, G12, C12, D13, A14, C14
 const int pins[]={35,51,67,83,99,120,121,122,147,176,182,178,195,208,210};
 for(unsigned i=0;i<sizeof pins/sizeof *pins;i++)s->pins[pins[i]]=1;
 float*p=s->p;
 switch(id){
 case 1:p[SINE]=0;p[SQUARE2]=3;p[SQUARE3]=2;p[TUNE3]=9.4f;p[SHAPE2]=3;break;
 case 2:p[SINE]=0;p[RAMP]=6;p[TUNE1]=5.33f;p[CUTOFF]=4;p[RESPONSE]=6;p[SWEEP]=2;p[DECAY]=5;
  s->pins[35]=0;s->pins[39]=1;s->pins[237]=1;s->pins[247]=2;break;
 case 3:p[SQUARE2]=4;p[TUNE2]=6.39f;p[RING]=6;
  s->pins[35]=s->pins[51]=0;s->pins[36]=s->pins[53]=1;break;
 case 4:p[SINE]=0;p[TRIANGLE2]=5;p[MIX]=6;p[SPRING]=8;p[DECAY]=4;break;
 }
 index_routes(s);
}
static void *create(const char*d,const char*j){
 Voice*s=calloc(1,sizeof(Engine));
 if(s)preset(s,1);
 return s;
}
static void silence(Engine*e){
 Voice*s=&e->main;
 memset(&s->phase,0,offsetof(Voice,pins)-offsetof(Voice,phase));
 memset(s->prev,0,sizeof s->prev);memset(s->ladder,0,sizeof s->ladder);s->warm=0;s->rng=12345;s->pn=0;
 memset(e->voices,0,sizeof(*e)-offsetof(Engine,voices));
}
static void start(Voice*s,int note,int vel){
 s->note=note;s->velocity=vel/100.f;s->gate=1;s->stage=1;s->timer=0;s->swell*=.15f;
}
static void dispatch(void*v,const uint8_t*m,int n,int src){
 if(n<3||m[1]>127)return;
 Engine*e=v;Voice*s=&e->main;int cmd=m[0]&240,key=m[1],mode=s->p[VOICES];
 if(cmd==176&&(key==120||key==123)){silence(e);return;}
 if(cmd!=128&&cmd!=144)return;
 int on=cmd==144&&m[2];
 e->held[key]=on?++e->serial:0;
 if(on)e->velocity[key]=m[2];
 if(mode==0||mode==2){
  int keys[8],count=0;
  for(int k=0;k<128;k++)if(e->held[k]){
   int j=count;
   while(j&&e->held[keys[j-1]]<e->held[k]){if(j<8)keys[j]=keys[j-1];j--;}
   if(j<8)keys[j]=k;
   if(count<8)count++;
  }
  if(!count){s->gate=0;return;}
  if(mode==2){
   float ph[8][3]={0},lay[8]={0};
   for(int i=0;i<count;i++)for(int j=0;j<s->pn;j++)if(keys[i]==s->notes[j]){
    memcpy(ph[i],s->phases[j],sizeof ph[i]);lay[i]=s->layers[j];
   }
   memcpy(s->phases,ph,sizeof ph);memcpy(s->layers,lay,sizeof lay);
   memcpy(s->notes,keys,count*sizeof(int));s->pn=count;
  }
  if(!s->gate||(on&&mode==0))start(s,keys[0],e->velocity[keys[0]]);
  else{s->note=keys[0];s->velocity=e->velocity[keys[0]]/100.f;}
  return;
 }
 int limit=mode==1?2:8,best=-1;
 for(int i=0;i<limit;i++){
  Voice*q=e->voices+i;
  if(e->age[i]&&q->note==key){if(!on){q->gate=0;return;}best=i;break;}
  if(best<0||!e->age[i]||(e->age[best]&&(q->gate<e->voices[best].gate||
     (q->gate==e->voices[best].gate&&e->age[i]<e->age[best]))))best=i;
 }
 if(!on)return;
 Voice*q=e->voices+best;memset(q,0,sizeof *q);
 q->rng=e->serial*7919u;e->age[best]=e->serial;e->released[best]=0;
 start(q,key,m[2]);
}
// Bounded rational saturation for the hot voice path.
static inline float sat(float x){
 if(x>=3)return 1;if(x<=-3)return -1;
 float x2=x*x;return x*(27+x2)/(27+9*x2);
}
static float clamp(float x,float lo,float hi){return fminf(hi,fmaxf(lo,x));}
static float lookup(const float*t,float ph){
 float a=ph*512;int i=(int)a;return t[i]+(a-i)*(t[i+1]-t[i]);
}
static float wave(int j,float ph,float shape,int bank){
 float a=clamp((shape-2)/3,0,2);int k=a>1;
 float x=lookup(waves[j][k][bank],ph);
 return x+(a-k)*(lookup(waves[j][k+1][bank],ph)-x);
}
static float osc(float*phase,float*params,int i,float step,int bank,float scan){
 float *p=params+4*i,ph=phase[i];
 float x=0;
 int shape=(int)params[WAVE1+i];
 if(shape>0){
  const int16_t*tab=shapes[shape-1][bank];float u=ph*512;int k=(int)u;
  x=(tab[k]+(u-k)*(tab[k+1]-tab[k]))*(p[2]+p[3])*(.055f/32768);
 }
 else{
  if(p[2]!=0)x=p[2]*wave(i*2,ph,p[1],bank);
  if(p[3]!=0)x+=p[3]*wave(i*2+1,ph,p[1],bank);
  x/=6;
 }
 if(scan>.001f){
  float pos=1+scan*31,u=ph*512;int a=(int)pos,k=(int)u;
  const int16_t*t0=shapes[a-1][bank],*t1=shapes[a<32?a:31][bank];
  float y0=t0[k]+(u-k)*(t0[k+1]-t0[k]),y1=t1[k]+(u-k)*(t1[k+1]-t1[k]);
  float y=(y0+(pos-a)*(y1-y0))*(p[2]+p[3])*(.055f/32768);
  x+=fminf(1,scan*4)*(y-x);
 }
 ph+=step;phase[i]=ph-floorf(ph);return x;
}
// Macro knobs: the few things that live outside the voice output.
static void field(Voice*s,float*p,float*g,float*w){
 memcpy(p,s->p,sizeof s->p);
 memcpy(g,s->gain,sizeof s->gain);
 for(int j=0;j<256;j++)w[j]=weight[s->pins[j]];
 float k[8];for(int i=0;i<8;i++)k[i]=.1f*s->p[SLOT_A+i];
 // Each knob also sweeps the instrument's own controls, from wherever the sound has them.
 #define UP(i,x) p[i]=clamp(p[i]+(x),0,10)
 #define TURN(i,x) p[i]=10-fabsf(fmodf(p[i]+(x),20)-10)
 // Shape: waveshapes and the balance between waveforms.
 TURN(SHAPE1,7*k[0]);TURN(SHAPE2,11*k[0]);TURN(SHAPE3,15*k[0]);
 UP(SQUARE2,3*k[0]);UP(TRIANGLE3,3*k[0]);p[SINE]*=1-.6f*k[0];
 // Dark and Focus bring the oscillators into the filter, then work its controls.
 float into=fminf(1,1.5f*fmaxf(k[1],k[2]));
 for(int i=0;i<3;i++){UP(FILTERED1+i,into*fmaxf(0,p[DRY1+i]-p[FILTERED1+i]));p[DRY1+i]*=1-.8f*into;}
 UP(CUTOFF,-3.5f*k[1]+2*k[2]);UP(POLES,5*k[1]);UP(CELL,3*k[1]);UP(COLOUR,-4*k[1]);
 UP(RESPONSE,7*k[2]);UP(MORPH,8*k[2]);UP(OTA,5*k[2]);UP(LFO_DEPTH,3*k[2]);
 // Contour: the envelope.
 UP(ATTACK,3*k[3]);UP(DECAY,4.5f*k[3]);UP(HOLD,3*k[3]);UP(SPRING,2*k[3]);
 // Pulse: the low-frequency oscillator and drift.
 UP(LFO_DEPTH,7*k[4]);UP(LFO_RATE,5*k[4]);UP(DRIFT,3*k[4]);
 // Stack: extra octaves, a fifth and the other oscillators' levels.
 UP(SUB,7*k[5]);UP(FIFTH,8*clamp(2*k[5]-.8f,0,1));
 UP(SQUARE3,4*k[5]);UP(TRIANGLE2,4*k[5]);
 // Grit: folding, ring modulation and noise.
 UP(FOLD,8*k[6]);UP(RING,6*k[6]);UP(NOISE,3*k[6]);UP(DRYNOISE,3*k[6]);
 // Space: width and the spring mix.
 UP(WIDTH,10*k[7]);UP(MIX,5*k[7]);UP(SPRING,6*k[7]);
 #undef UP
 #undef TURN
 s->send[0]=7*k[7];s->send[1]=5*clamp(2*k[7]-.6f,0,1);
 s->send[2]=4*k[6];s->send[3]=2*k[6];
}
static void chunk(Voice*s,int16_t*out,int n,float*target,float*tg,float*tw,float alpha){
 float p[COUNT],step[8][3],*gain=s->sg,*pins=s->pinsmooth;
 for(int j=0;j<COUNT;j++)p[j]=s->smooth[j]+=alpha*(target[j]-s->smooth[j]);
 for(int j=0;j<8;j++)gain[j]+=alpha*(tg[j]-gain[j]);
 for(int j=0;j<256;j++)pins[j]+=alpha*(tw[j]-pins[j]);
 for(int j=VOICES;j<=WAVE3;j++)p[j]=target[j];
 p[TUNE1]=s->smooth[TUNE1]=target[TUNE1];p[TUNE2]=s->smooth[TUNE2]=target[TUNE2];p[TUNE3]=s->smooth[TUNE3]=target[TUNE3];
 for(int row=0;row<16;row++)for(int col=8;col<=10;col++)pins[row*16+col]=tw[row*16+col];
 int dest[]={SHAPE1,SHAPE2,SHAPE3,VOLUME,RING,NOISE,SPRING,RESPONSE,TUNE1,TUNE2,TUNE3,DECAY,MIX,CUTOFF};
 for(int j=0;j<14;j++){
  float x=pins[224+j]*(gain[6]*(p[STICK_X]-5))+pins[240+j]*(gain[7]*(p[STICK_Y]-5));
  p[dest[j]]=clamp(p[dest[j]]+x,0,10);
 }int bank[8][3],voices=s->pn?s->pn:1;
 float scale=1/sqrtf(voices),roots[8];
 s->warm+=(s->env-s->warm)*(.000013f*n);
 const float offset[3]={-.62f,.29f,.91f};
 for(int h=0;h<voices;h++){
 int key=s->pn?s->notes[h]:s->note;
 roots[h]=220*exp2f((key-69)/12.f)/SR;
 for(int j=0;j<3;j++){
  float freq=base[j]*exp2f(pins[120+j]*(key-60)/12.f+(p[j*4]-(j==2?8:6))*slope[j]);
  freq*=exp2f(.0015f*p[DRIFT]*sinf(s->wand+j*2.0944f));
  // Shared die temperature, residual pitch-scale mismatch in cents/octave.
  if(p[HEAT]+p[TRACKING]>.0001f){
   float cents=offset[j]*(p[HEAT]*s->warm+.16f*p[TRACKING]*(key-60)/12.f);
   freq*=exp2f(cents/1200);
  }
  step[h][j]=fminf(freq/SR,.48f);bank[h][j]=0;
  while(bank[h][j]<7&&step[h][j]*(128>>bank[h][j])>.49f)bank[h][j]++;
 }
 }
 float attack=1/(SR*(.002f+3*powf(p[ATTACK]*.1f,3)));
 float decay=1/(SR*(.004f+5*powf(p[DECAY]*.1f,3)));
 float damping=2-.197f*p[RESPONSE];
 float tone=.005f+.009f*p[COLOUR]*p[COLOUR];
 float g=0,rate=6.2831853f*.03f*exp2f(.9f*p[LFO_RATE])/SR;

 s->wand=fmodf(s->wand+n*.000023f,6.2831853f);
 float mk[8];for(int j=0;j<8;j++)mk[j]=.1f*p[SLOT_A+j];
 // Dark: low-pass from fully open down to about 150 Hz, following the keyboard.
 float track=exp2f((s->note-60)/24.f);
 float darkG=tanf(3.14159265f*fminf(16000,16000*exp2f(-5.6f*mk[1])*track)/SR);
 // Focus: resonant band that climbs through the vowel range.
 float focusG=tanf(3.14159265f*280*exp2f(3.2f*mk[2])/SR);
 float swellUp=1/(SR*(.004f+1.6f*mk[3]*mk[3]));
 float pulseStep=(2+7*mk[4])/SR;
 for(int i=0;i<n;i++){
  float bus[16]={0},x[4]={0};
  for(int r=0;r<s->count;r++){
   int u=s->route[r],row=u>>4,col=u&15;
   if(row==7&&col>=8&&col<=10)continue;
   bus[col]+=pins[u]*s->prev[row];
  }
  switch(s->stage){
  case 1:if((s->env+=attack)>=1){s->env=1;s->stage=2;s->timer=0;}break;
  case 2:if(++s->timer>p[HOLD]*4410&&(!s->gate||p[REPEAT]<10))s->stage=3;break;
  case 3:if((s->env-=decay/clamp(1+bus[11],.1f,10))<=0){s->env=0;s->timer=0;s->stage=4;}break;
  case 4:if(s->gate&&p[REPEAT]<10&&++s->timer>p[REPEAT]*4410)s->stage=1;break;
  }
  float tri=0,extra=0;
  for(int h=0;h<voices;h++){
   float*ph=s->pn?s->phases[h]:s->phase;
   float y=osc(ph,p,1,clamp(step[h][1]*(1+bus[9]),0,.48f),bank[h][1],mk[0]);
   x[1]+=scale*y;
   float old=ph[2],z=osc(ph,p,2,clamp(step[h][2]*(1+bus[10]),0,.48f),bank[h][2],mk[0]);
   x[2]+=scale*z;
   tri+=scale*(p[WAVE3]?z*p[TRIANGLE3]/fmaxf(.001f,p[TRIANGLE3]+p[SQUARE3]):p[TRIANGLE3]*wave(5,old,p[SHAPE3],bank[h][2])/6);
   x[0]+=scale*osc(ph,p,0,clamp(step[h][0]*(1+bus[8]+p[FM]*y),0,.48f),bank[h][0],mk[0]);
   float *layer=s->pn?s->layers+h:&s->layer;
   *layer+=roots[h];if(*layer>=1)*layer-=1;
   if(mk[5]>.001f){
    float a=6.2831853f**layer;
    extra+=scale*.2f*s->env*s->velocity*(fminf(1,mk[5]*3)*sat(2.5f*sinf(a))
      +.7f*clamp(mk[5]*3-1,0,1)*sinf(3*a)+.55f*clamp(mk[5]*3-2,0,1)*sinf(4*a));
   }
   if(p[SUB]||p[FIFTH])extra+=scale*.024f*s->env*s->velocity*(p[SUB]*sinf(6.2831853f**layer)+p[FIFTH]*sinf(18.849556f**layer));
  }
  s->rng=1664525u*s->rng+1013904223u;
  float white=(s->rng>>8)*(1.f/8388608)-1;
  s->noise+=tone*(white-s->noise);
  x[3]=.05f*p[NOISE]*(p[COLOUR]<5?s->noise+(white-s->noise)*p[COLOUR]*.2f:white-s->noise*(p[COLOUR]-5)*.2f);
  float in=bus[7],dry=bus[3];
  for(int j=0;j<4;j++)in+=x[j]*p[FILTERED1+j]*.1f;
  s->prev[2]=x[0]*p[DRY1]*.1f;s->prev[3]=x[1]*p[DRY2]*.1f;

  s->prev[4]=(x[2]-tri)*p[DRY3]*.1f;s->prev[5]=tri*p[DRY3]*.1f;
  s->prev[6]=x[3]*p[DRYNOISE]*.1f;s->prev[7]=(s->note-60)/12.f;s->prev[8]=s->velocity;
  s->prev[10]=s->env*gain[2];
  s->prev[12]=clamp(bus[4]*bus[5]*p[RING]*.3f,-2,2);
  // Trapezoidal state variable low-pass.
  s->motion+=rate;if(s->motion>=6.2831853f)s->motion-=6.2831853f;
  if(!(i&15))g=tanf(3.14159265f*18*exp2f(clamp(p[CUTOFF]+.45f*p[LFO_DEPTH]*sinf(s->motion)+s->env*p[SWEEP]+bus[13]*4,0,10))/SR);
  if(p[CELL]>.001f){
   float k=.43f*p[CELL];
   in=sat(k*in)*(1+.24f*k)/k;
  }
  float b=(s->band+g*(in-s->low))/(1+g*(g+damping));
  float l=s->low+g*b;
  s->band=2*b-s->band;s->low=2*l-s->low;
  float high=in-l-damping*b,m=p[MORPH]*.2f;
  float filtered=m<1?l+m*(b-l):b+(m-1)*(high-b);
  // Four trapezoidal integrators. Solve instantaneous global feedback
  // from the cascade gain and its delayed state before updating the cells.
  if(p[POLES]>.001f){
   float a=g/(1+g),q=1-a,*st=s->ladder;
   float memory=q*(st[3]+a*(st[2]+a*(st[1]+a*st[0])));
   float res=.37f*p[RESPONSE];
   float u=(in-res*memory)/(1+res*a*a*a*a);
   float tap4[5]={clamp(u,-3,3)};
   for(int k=0;k<4;k++){
    float delta=(tap4[k]-st[k])*a;
    tap4[k+1]=st[k]+delta;st[k]=clamp(st[k]+2*delta,-6,6);
   }
   float lp=tap4[4],bp=4*(tap4[2]-2*tap4[3]+lp);
   float hp=tap4[0]-4*tap4[1]+6*tap4[2]-4*tap4[3]+lp;
   float alt=m<1?lp+m*(bp-lp):bp+(m-1)*(hp-bp);
   filtered+=.1f*p[POLES]*(alt-filtered);
  }else memset(s->ladder,0,sizeof s->ladder);
  s->prev[9]=clamp(filtered*gain[0],-2,2);
  if(p[OTA]>.001f){
   float current=.55f*p[OTA];
   dry=sat(current*dry)*(1+.11f*current)/current;
  }
  s->prev[11]=clamp(dry*s->env*s->velocity*gain[1],-2,2);
  float y=bus[6];
  unsigned t=s->pos++&4095;
  float a=s->tail[(t+4096-1327)&4095],r=s->tail[(t+4096-2081)&4095];
  s->tail[t]=clamp(y+(.2f+.027f*p[SPRING])*(a-r),-2,2);
  s->prev[13]=(a+r)*.05f*clamp(p[MIX]+5*bus[12],0,10);
  s->history[t&511]=.5f*(bus[0]+bus[2])+extra;
  float side=.045f*p[WIDTH]*s->history[(t+512-397)&511];
  // Contour swells each note in; Pulse moves level and position.
  if(s->gate)s->swell+=swellUp*(1.3f-s->swell);
  s->swell=fminf(1,s->swell);
  s->pulse+=pulseStep;if(s->pulse>=1)s->pulse-=1;
  float wob=sinf(6.2831853f*s->pulse),wob2=cosf(6.2831853f*s->pulse);
  for(int c=0;c<2;c++){
   float z=clamp(bus[c*2]*(1+bus[14+c]),-2,2);
   s->prev[c]=z;
   z=(z*gain[3+c]+extra+(c?side:-side))*gain[5];
   if(p[FOLD]>0){
    float drive=z*(1+1.4f*p[FOLD]);
    float folded=1-fabsf(drive-4*floorf((drive+1)*.25f)-1);
    z+=(folded-z)*p[FOLD]*.1f;
   }
   z*=p[VOLUME]*.125f;
   // Grit: wavefolding plus breath noise that follows the envelope.
   if(mk[6]>.001f){
    float d=z*(1+9*mk[6]),folded=1-fabsf(d-4*floorf((d+1)*.25f)-1);
    z+=mk[6]*(folded*.42f-z)+.07f*mk[6]*mk[6]*white*s->env*s->velocity;
   }
   float lo,bp;
   if(mk[1]>.001f){
    svf(&s->dark[c],z,darkG,1.1f,&lo,&bp);
    z+=fminf(1,mk[1]*5)*(lo*(1+.5f*mk[1])-z);
   }
   if(mk[2]>.001f){
    svf(&s->focus[c],z,focusG,.28f,&lo,&bp);
    z+=mk[2]*(bp*.75f-z*.75f);
   }
   if(mk[1]+mk[2]>.001f)z*=1+1.4f*mk[1]*mk[1]+9*mk[2]*mk[2]; // level makeup
   if(mk[3]>.001f)z*=1-fminf(1,mk[3]*4)*(1-s->swell);
   if(mk[4]>.001f)z*=(1-.5f*mk[4]*(1+wob))*(1+.6f*mk[4]*(c?-wob2:wob2));
   if(fabsf(z)>.8f)z=copysignf(.8f+.19f*tanhf((fabsf(z)-.8f)/.19f),z);
   out[2*i+c]=lrintf(32767*z);
  }
 }
}
static void single(Voice*s,int16_t*out,int n,float*target,float*tg,float*tw){
 s->count=0;
 for(int j=0;j<224;j++)if(tw[j]||s->pinsmooth[j]>1e-5f)s->route[s->count++]=j;
 float tau=SR*(.012f+.008f*target[GLIDE]*target[GLIDE]);
 while(n>0){
  int len=n>64?64:n;
  chunk(s,out,len,target,tg,tw,s->active?1-expf(-len/tau):1);
  s->active=1;out+=2*len;n-=len;
 }
}
#include "returns.h"
#include "arp.h"
static int get(void*v,const char*k,char*b,int n){
 Voice*s=v;const char*str=NULL;
 if(!strncmp(k,"slot_name_",10)&&k[10]>='a'&&k[10]<='h')return snprintf(b,n,"%s",macroNames[k[10]-'a']);
 if(!strcmp(k,"preset"))return snprintf(b,n,"%d",s->preset);
 if(!strcmp(k,"preset_count"))return snprintf(b,n,"806");
 if(!strcmp(k,"preset_name"))return snprintf(b,n,"%s",s->preset<=800?patches[s->preset].name:names[s->preset-801]);
 if(!strcmp(k,"state")){
  if(n<VOICES*4+128+5+2*(COUNT-VOICES)+1)return -1;
  int len=snprintf(b,n,"S6%03d",s->preset);
  for(int i=0;i<VOICES;i++)len+=snprintf(b+len,n-len,"%04d",(int)roundf(s->p[i]*100));
  for(int i=VOICES;i<CLOCK;i++)len+=snprintf(b+len,n-len,"%02x",(int)roundf(s->p[i]*(i<DRIVE?1:10)));
  for(int i=CLOCK;i<SATURATE;i++)len+=snprintf(b+len,n-len,"%02x",(int)s->p[i]+32);
  for(int i=SATURATE;i<COUNT;i++)len+=snprintf(b+len,n-len,"%02x",(int)roundf(s->p[i]*10));
  for(int i=0;i<256;i+=2)b[len++]="0123456789abcdef"[4*s->pins[i]+s->pins[i+1]];
  b[len]=0;return len;
 }
 if(!strcmp(k,"matrix")&&n>=257){for(int i=0;i<256;i++)b[i]='0'+s->pins[i];b[256]=0;return 256;}
 if(!strcmp(k,"pin"))return snprintf(b,n,"%d",s->pins[cursor(s)]);
 if(!strcmp(k,"name"))str="LE-YOTO";
 else if(!strcmp(k,"module_id"))str="le-yoto";
 else if(!strcmp(k,"chain_params"))str=chain;
 else if(!strcmp(k,"ui_hierarchy"))str=ui;
 else if(!strcmp(k,"ready"))str="1";
 if(str){if(strlen(str)>=(size_t)n)return -1;strcpy(b,str);return strlen(str);}
 for(int i=0;i<COUNT;i++)if(!strcmp(k,keys[i]))return snprintf(b,n,"%.4f",s->p[i]);
 return -1;
}
static void set(void*v,const char*k,const char*x){
 Voice*s=v;
 if(!strcmp(k,"preset")){int mode=s->p[VOICES];float perf[SATURATE-LATCH];
  memcpy(perf,s->p+LATCH,sizeof perf);preset(s,atoi(x));s->p[VOICES]=mode;
  memcpy(s->p+LATCH,perf,sizeof perf);return;}
 if(!strcmp(k,"state")){
  int legacy=!strncmp(x,"S2",2),num=legacy?MORPH:SATURATE;
  int off=legacy?3:5;
  int v6=!strncmp(x,"S6",2),v5=v6||!strncmp(x,"S5",2),modern=v5||!strncmp(x,"S4",2);if(!legacy)num=VOICES;
  int extra=v6?2*(COUNT-SATURATE):0;
  if(strlen(x)!=off+num*4+(v5?128+2*(SATURATE-VOICES)+extra:modern?168:256)||(!modern&&!legacy&&strncmp(x,"S3",2)))return;
  int id=0;for(int j=2;j<off;j++){if(x[j]<'0'||x[j]>'9')return;id=id*10+x[j]-'0';}
  if(legacy)id+=801;
  if(id>=806)return;
  float p[COUNT];memcpy(p,defaults,sizeof p);
  const char*t=x+off;
  for(int i=0;i<num;i++){
   int a=0;
   for(int j=0;j<4;j++){if(*t<'0'||*t>'9')return;a=a*10+(*t++-'0');}
   if((i==FIELD_X&&a>900)|| (a>1000&&i!=ROW&&i!=COLUMN))return;
   if((i==ROW||i==COLUMN)&&(a<100||a>1600||a%100))return;
   p[i]=a*.01f;
  }
  if(modern)for(int i=VOICES;i<(v5?SATURATE:HEAT);i++){
   int val=0;
   for(int j=0;j<2;j++){char c=*t++;int d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;if(d<0)return;val=16*val+d;}
   if(i>=CLOCK){val-=32;if(val<rhythmMin[i-CLOCK]||val>rhythmMax[i-CLOCK])return;p[i]=val;continue;}
   if((i==CABINET&&(val>30||val%10))||(i==SCANNER&&val>30)||(i==SPEED&&val>10)||val>(i==VOICES?3:i<DRIVE?65:100))return;
   if(i>=LATCH&&i<=OCTAVES&&(val%10||val>10*perfMax[i-LATCH]||(i==OCTAVES&&val<10)))return;
   p[i]=val/(i<DRIVE?1.f:10.f);
  }
  if(v6)for(int i=SATURATE;i<COUNT;i++){
   int val=0;
   for(int j=0;j<2;j++){char c=*t++;int d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;if(d<0)return;val=16*val+d;}
   if(val>(i==TIMING?50:i==BIG_AIR?30:100))return;
   p[i]=val/10.f;
  }
  // Controls that are no longer on the surface must not stay stuck on.
  if(!v6)p[HEAT]=p[TRACKING]=p[TRIODE]=p[OTA]=0;
  char unpacked[257];
  if(modern){
   for(int i=0;i<128;i++){
    const char*hex="0123456789abcdef";const char*ptr=strchr(hex,t[i]);if(!ptr)return;
    unpacked[2*i]='0'+(ptr-hex)/4;unpacked[2*i+1]='0'+(ptr-hex)%4;
   }
   unpacked[256]=0;t=unpacked;
  }
  for(int i=0;i<256;i++)if(t[i]<'0'||t[i]>'3')return;
  silence(v);preset(s,id);memcpy(s->p,p,sizeof p);set(s,"matrix",t);return;
 }
 if(!strcmp(k,"panic")){silence(v);return;}
 if(!strcmp(k,"matrix")&&strlen(x)==256){
  for(int i=0;i<256;i++)if(x[i]<'0'||x[i]>'3')return;
  for(int i=0;i<256;i++)s->pins[i]=x[i]-'0';
  index_routes(s);return;
 }
 for(int i=0;i<COUNT;i++)if(!strcmp(k,keys[i])){
  float f=strtof(x,NULL);if(!isfinite(f))return;
  if(i>=VOICES&&i<=WAVE3){
   if(i==VOICES){const char*mode[]={"MONO","DUO","PARA","POLY"};for(int j=0;j<4;j++)if(!strcmp(x,mode[j]))f=j;}
   f=roundf(clamp(f,0,i==VOICES?3:65));
   if(i==VOICES&&f!=s->p[i])silence(v);
   s->p[i]=f;return;
  }
  if(i==HEAT)s->p[TRACKING]=.6f*clamp(f,0,10);
  if(i==POLES)s->p[CELL]=.5f*clamp(f,0,10);
  if(i==TRIODE)s->p[OTA]=.35f*clamp(f,0,10);
  if(i==TIMING||i==BIG_AIR){
   static const char*a[]={"Snap","Punch","Smooth","Auto Fast","Auto Mid","Auto Slow"},*b[]={"Off","Big","Air","Both"};
   for(int j=0;j<(i==TIMING?6:4);j++)if(!strcmp(x,i==TIMING?a[j]:b[j]))f=j;
   s->p[i]=roundf(clamp(f,0,i==TIMING?5:3));return;
  }
  if(i>=SATURATE){s->p[i]=clamp(f,0,10);return;}
  if(i==MIC){s->p[DISTANCE]=.65f*clamp(f,0,10);s->p[ROOM]=.6f*clamp(f,0,10);}
  if(i>=CLOCK){rhythm_set(v,i,f,x);return;}
  if(i>=LATCH){
   performance_set(v,i,f,x);return;
  }
  if(i==CABINET){
   const char*labels[]={"Direct","Combo","Open back","Studio"};
   for(int j=0;j<4;j++)if(!strcmp(x,labels[j]))f=j;
   s->p[i]=roundf(clamp(f,0,3));return;
  }
  if(i==SCANNER||i==SPEED){
   const char*labels[]={"Off","Chorus","Vibrato","Both","Slow","Fast"};
   for(int j=0;j<6;j++)if(!strcmp(x,labels[j]))f=j%4;
   s->p[i]=roundf(clamp(f,0,i==SPEED?1:3));return;
  }
  if(i==PIN){s->pins[cursor(s)]=roundf(clamp(f,0,3));index_routes(s);}
  else s->p[i]=(i==ROW||i==COLUMN)?roundf(clamp(f,1,16)):clamp(f,0,i==FIELD_X?9:10);
  return;
 }
}
static int err(void*v,char*b,int n){if(n)b[0]=0;return 0;}
// Only navigation, state and the shared 6 x 8 surface are externally writable.
static int exposed_key(const char*k){
 for(int i=0;i<48;i++)if(!strcmp(k,keys[exposed[i]]))return 1;
 return !strcmp(k,"preset")||!strcmp(k,"state")||!strcmp(k,"panic");
}
static void host_set(void*v,const char*k,const char*x){if(exposed_key(k))set(v,k,x);}
static int host_get(void*v,const char*k,char*b,int n){
 if(!exposed_key(k))for(int i=0;i<COUNT;i++)if(!strcmp(k,keys[i]))return -1;
 return get(v,k,b,n);
}
static plugin_api_v2_t api={2,create,free,midi,host_set,host_get,err,render};
plugin_api_v2_t* move_plugin_init_v2(const host_api_v1_t*h){tempo_query=h?h->get_bpm:NULL;beat_query=h?h->get_beat_position:NULL;return &api;}
