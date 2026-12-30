#include "plugin_api_v1.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "controls.h"
#include "waves.h"
#include "factory.h"
#define SR 44100
typedef struct {
 float p[COUNT],phase[3],motion,wand,layer,history[512],env,low,band,noise,tail[4096],velocity;
 unsigned rng,pos,timer;
 int note,gate,stage;
 unsigned char pins[256],route[256];
 int count,preset;
 float prev[14],gain[8];
 float smooth[COUNT],sg[8],pinsmooth[256],xy[2];
 int active,slots[8];
} Voice;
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
 Voice*s=calloc(1,sizeof *s);
 if(s)preset(s,1);
 return s;
}
static void midi(void*v,const uint8_t*m,int n,int src){
 if(n<3)return;
 Voice*s=v;int cmd=m[0]&240;
 if(cmd==144&&m[2]){
  s->note=m[1];s->velocity=m[2]/100.f;s->gate=1;s->stage=1;s->timer=0;
 }else if((cmd==128||cmd==144)&&m[1]==s->note)s->gate=0;
 else if(cmd==176&&(m[1]==120||m[1]==123)){s->gate=0;s->stage=0;s->env=0;memset(s->prev,0,sizeof s->prev);memset(s->tail,0,sizeof s->tail);}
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
static float osc(Voice*s,float*params,int i,float step,int bank){
 float *p=params+4*i,ph=s->phase[i];
 float x=(p[2]*wave(i*2,ph,p[1],bank)+p[3]*wave(i*2+1,ph,p[1],bank))/6;
 ph+=step;s->phase[i]=ph-floorf(ph);return x;
}
// Seeded A-D / E-H field. One voice with interpolated controls and routing.
static void deal(Voice*s){
 unsigned z=1u+s->preset*1001u+(unsigned)roundf(s->p[SHUFFLE]*100);
 for(int j=0;j<8;j++){
  int unique;
  do{
   z^=z<<13;z^=z>>17;z^=z<<5;
   s->slots[j]=1+z%800;unique=s->slots[j]!=s->preset;
   for(int k=0;k<j;k++)if(s->slots[k]==s->slots[j])unique=0;
  }while(!unique);
 }
}
static void field(Voice*s,float*p,float*g,float*w){
 deal(s);
 float x=0,y=0,total=0;
 for(int i=0;i<8;i++){
  float a=s->p[SLOT_A+i]*.1f;
  x+=a*(i%4);y+=a*(i/4);total+=a;
 }
 float rest=1-fminf(1,total);
 x=(x+rest*s->p[FIELD_X]/3)/fmaxf(1,total);
 y=(y+rest*s->p[FIELD_Y]*.1f)/fmaxf(1,total);
 s->xy[0]=x;s->xy[1]=y;
 float mix=1-rest*(1-s->p[AMOUNT]*.1f);
 memcpy(p,s->p,sizeof s->p);
 for(int j=0;j<=MIX;j++)p[j]*=1-mix;
 for(int j=0;j<8;j++)g[j]=s->gain[j]*(1-mix);
 for(int j=0;j<256;j++)w[j]=weight[s->pins[j]]*(1-mix);
 for(int i=0;i<8;i++){
  float a=mix*fmaxf(0,1-fabsf(x-i%4))*(i<4?1-y:y);
  if(a<=0)continue;
  int id=s->slots[i];const float*f=patches[id].v;
  for(int j=0;j<17;j++)p[j]+=a*f[j];
  p[VOLUME]+=a*f[17];
  for(int j=0;j<6;j++)p[ATTACK+j]+=a*f[j+18];
  for(int j=0;j<5;j++)g[j]+=a*f[j+24]*.1f;
  g[5]+=a*.32f*powf(10,f[31]/20);
  for(int j=6;j<8;j++)g[j]+=a*f[j+26]*.1f;
  for(int j=0;j<256;j++)w[j]+=a*weight[patches[id].pins[j]];
 }
}
static void chunk(Voice*s,int16_t*out,int n,float*target,float*tg,float*tw,float alpha){
 float p[COUNT],step[3],*gain=s->sg,*pins=s->pinsmooth;
 for(int j=0;j<COUNT;j++)p[j]=s->smooth[j]+=alpha*(target[j]-s->smooth[j]);
 for(int j=0;j<8;j++)gain[j]+=alpha*(tg[j]-gain[j]);
 for(int j=0;j<256;j++)pins[j]+=alpha*(tw[j]-pins[j]);
 int dest[]={SHAPE1,SHAPE2,SHAPE3,VOLUME,RING,NOISE,SPRING,RESPONSE,TUNE1,TUNE2,TUNE3,DECAY,MIX,CUTOFF};
 for(int j=0;j<14;j++){
  float x=pins[224+j]*(gain[6]*(p[STICK_X]-5))+pins[240+j]*(gain[7]*(p[STICK_Y]-5));
  p[dest[j]]=clamp(p[dest[j]]+x,0,10);
 }int bank[3];
 for(int j=0;j<3;j++){
  float freq=base[j]*exp2f(pins[120+j]*(s->note-60)/12.f+(p[j*4]-(j==2?8:6))*slope[j]);
  freq*=exp2f(.0015f*p[DRIFT]*sinf(s->wand+j*2.0944f));
  step[j]=fminf(freq/SR,.48f);bank[j]=0;
  while(bank[j]<7&&step[j]*(128>>bank[j])>.49f)bank[j]++;
 }
 float attack=1/(SR*(.002f+3*powf(p[ATTACK]*.1f,3)));
 float decay=1/(SR*(.004f+5*powf(p[DECAY]*.1f,3)));
 float damping=2-.197f*p[RESPONSE];
 float tone=.005f+.009f*p[COLOUR]*p[COLOUR];
 float g=0,rate=6.2831853f*.03f*exp2f(.9f*p[LFO_RATE])/SR;
 float root=220*exp2f((s->note-69)/12.f)/SR;
 s->wand=fmodf(s->wand+n*.000023f,6.2831853f);
 for(int i=0;i<n;i++){
  float bus[16]={0},x[4];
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
  x[1]=osc(s,p,1,clamp(step[1]*(1+bus[9]),0,.48f),bank[1]);
  float phase3=s->phase[2];x[2]=osc(s,p,2,clamp(step[2]*(1+bus[10]),0,.48f),bank[2]);
  x[0]=osc(s,p,0,clamp(step[0]*(1+bus[8]+p[FM]*x[1]),0,.48f),bank[0]);
  s->rng=1664525u*s->rng+1013904223u;
  float white=(s->rng>>8)*(1.f/8388608)-1;
  s->noise+=tone*(white-s->noise);
  x[3]=.05f*p[NOISE]*(p[COLOUR]<5?s->noise+(white-s->noise)*p[COLOUR]*.2f:white-s->noise*(p[COLOUR]-5)*.2f);
  float in=bus[7],dry=bus[3];
  for(int j=0;j<4;j++)in+=x[j]*p[FILTERED1+j]*.1f;
  s->prev[2]=x[0]*p[DRY1]*.1f;s->prev[3]=x[1]*p[DRY2]*.1f;
  float tri=p[TRIANGLE3]*wave(5,phase3,p[SHAPE3],bank[2])/6;
  s->prev[4]=(x[2]-tri)*p[DRY3]*.1f;s->prev[5]=tri*p[DRY3]*.1f;
  s->prev[6]=x[3]*p[DRYNOISE]*.1f;s->prev[7]=(s->note-60)/12.f;s->prev[8]=s->velocity;
  s->prev[10]=s->env*gain[2];
  s->prev[12]=clamp(bus[4]*bus[5]*p[RING]*.3f,-2,2);
  // Trapezoidal state variable low-pass.
  s->motion+=rate;if(s->motion>=6.2831853f)s->motion-=6.2831853f;
  if(!(i&15))g=tanf(3.14159265f*18*exp2f(clamp(p[CUTOFF]+.45f*p[LFO_DEPTH]*sinf(s->motion)+s->env*p[SWEEP]+bus[13]*4,0,10))/SR);
  float b=(s->band+g*(in-s->low))/(1+g*(g+damping));
  float l=s->low+g*b;
  s->band=2*b-s->band;s->low=2*l-s->low;
  float high=in-l-damping*b,m=p[MORPH]*.2f;
  float filtered=m<1?l+m*(b-l):b+(m-1)*(high-b);
  s->prev[9]=clamp(filtered*gain[0],-2,2);
  s->prev[11]=clamp(dry*s->env*s->velocity*gain[1],-2,2);
  float y=bus[6];
  unsigned t=s->pos++&4095;
  float a=s->tail[(t+4096-1327)&4095],r=s->tail[(t+4096-2081)&4095];
  s->tail[t]=clamp(y+(.2f+.027f*p[SPRING])*(a-r),-2,2);
  s->prev[13]=(a+r)*.05f*clamp(p[MIX]+5*bus[12],0,10);
  s->layer+=root;if(s->layer>=1)s->layer-=1;
  float extra=0;
  if(p[SUB]||p[FIFTH])extra=.024f*s->env*s->velocity*(p[SUB]*sinf(6.2831853f*s->layer)+p[FIFTH]*sinf(18.849556f*s->layer));
  s->history[t&511]=.5f*(bus[0]+bus[2])+extra;
  float side=.045f*p[WIDTH]*s->history[(t+512-397)&511];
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
   if(fabsf(z)>.8f)z=copysignf(.8f+.19f*tanhf((fabsf(z)-.8f)/.19f),z);
   out[2*i+c]=lrintf(32767*z);
  }
 }
}
static void render(void*v,int16_t*out,int n){
 Voice*s=v;float target[COUNT],tg[8],tw[256];
 field(s,target,tg,tw);
 s->count=0;
 for(int j=0;j<224;j++)if(tw[j]||s->pinsmooth[j]>1e-5f)s->route[s->count++]=j;
 float tau=SR*(.012f+.008f*target[GLIDE]*target[GLIDE]);
 while(n>0){
  int len=n>32?32:n;
  chunk(s,out,len,target,tg,tw,s->active?1-expf(-len/tau):1);
  s->active=1;out+=2*len;n-=len;
 }
}
static int get(void*v,const char*k,char*b,int n){
 Voice*s=v;const char*str=NULL;
 if(!strncmp(k,"slot_name_",10)&&k[10]>='a'&&k[10]<='h'){deal(s);return snprintf(b,n,"%s",patches[s->slots[k[10]-'a']].name);}
 if(!strcmp(k,"preset"))return snprintf(b,n,"%d",s->preset);
 if(!strcmp(k,"preset_count"))return snprintf(b,n,"806");
 if(!strcmp(k,"preset_name"))return snprintf(b,n,"%s",s->preset<=800?patches[s->preset].name:names[s->preset-801]);
 if(!strcmp(k,"state")){
  if(n<COUNT*4+263)return -1;
  int len=snprintf(b,n,"S3%03d",s->preset);
  for(int i=0;i<COUNT;i++)len+=snprintf(b+len,n-len,"%04d",(int)roundf(s->p[i]*100));
  return len+get(v,"matrix",b+len,n-len);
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
 if(!strcmp(k,"preset")){preset(s,atoi(x));return;}
 if(!strcmp(k,"state")){
  int legacy=!strncmp(x,"S2",2),num=legacy?MORPH:COUNT;
  int off=legacy?3:5;
  if(strlen(x)!=off+num*4+256||(!legacy&&strncmp(x,"S3",2)))return;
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
  for(int i=0;i<256;i++)if(t[i]<'0'||t[i]>'3')return;
  preset(s,id);memcpy(s->p,p,sizeof p);set(s,"matrix",t);return;
 }
 if(!strcmp(k,"panic")){memset(&s->phase,0,offsetof(Voice,pins)-offsetof(Voice,phase));s->rng=12345;memset(s->prev,0,sizeof s->prev);}
 if(!strcmp(k,"matrix")&&strlen(x)==256){
  for(int i=0;i<256;i++)if(x[i]<'0'||x[i]>'3')return;
  for(int i=0;i<256;i++)s->pins[i]=x[i]-'0';
  index_routes(s);return;
 }
 for(int i=0;i<COUNT;i++)if(!strcmp(k,keys[i])){
  float f=strtof(x,NULL);if(!isfinite(f))return;
  if(i==PIN){s->pins[cursor(s)]=roundf(clamp(f,0,3));index_routes(s);}
  else s->p[i]=(i==ROW||i==COLUMN)?roundf(clamp(f,1,16)):clamp(f,0,i==FIELD_X?9:10);
  return;
 }
}
static int err(void*v,char*b,int n){if(n)b[0]=0;return 0;}
static plugin_api_v2_t api={2,create,free,midi,set,get,err,render};
plugin_api_v2_t* move_plugin_init_v2(const host_api_v1_t*h){return &api;}
