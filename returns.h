// Stereo send rack. Ring buffers are powers of two. Fractional reads keep
// pitch continuous as tape speed and horn distance change.
static float tap(float*b,unsigned mask,unsigned t,float delay){
 unsigned k=(unsigned)delay;
 float x=b[(t-k)&mask];
 return x+(delay-k)*(b[(t-k-1)&mask]-x);
}
static float wrap(float a){return a>6.2831853f?a-6.2831853f:a;}
#include "circuit.h"
static void returns(Engine*e,float*l,float*r){
 unsigned t=e->tick++;
 float *p=e->main.p,*f=e->fx,*rot=e->rot;
 for(int j=0;j<8;j++){
  f[j]+=.002f*(p[DRIVE+j]-f[j]);
  rot[j]+=.002f*(p[ROTARY+j]-rot[j]);
 }
 float pair[2]={*l,*r};
 if(f[0]>.001f){
  float bias=(f[1]-5)*.115f,k=1+.56f*f[0],zero=tanhf(bias);
  for(int c=0;c<2;c++){
   float a=pair[c],z=(tanhf(k*a+bias)-zero)/(1+.09f*f[0]);
   pair[c]=a+(z-a)*f[0]*.1f;
  }
 }
 input_board(e,pair);
 float send=(pair[0]+pair[1])*.5f;
 if(f[2]>.0001f)e->tankTail=SR*5;
 if(e->tankTail){e->tankTail--;
 // Dispersive chain into two coupled spring paths.
 float z=send*f[2]*.1f;
 for(int i=0;i<4;i++){
  float a=.43f+.115f*i,prev=e->allpass[i]-a*z;
  e->allpass[i]=z+a*prev;z=prev;
 }
 // Four dispersive paths with energy-preserving reflection and treble loss.
 const unsigned length[]={971,1433,2081,2797};
 float sumTank=0,read[4];
 for(int j=0;j<4;j++){
  read[j]=e->spring[j][(t-length[j])&4095];
  e->damping[j]+=(.91f-.078f*f[3])*(read[j]-e->damping[j]);
  sumTank+=e->damping[j];
 }
 for(int j=0;j<4;j++){
  float loop=(.915f-.011f*f[3])*(e->damping[j]-.5f*sumTank);
  e->spring[j][t&4095]=tanhf(loop+(j==2?-.42f:.42f)*z);
 }
 pair[0]+=.18f*(read[0]+read[2]-read[3])+.09f*z;
 pair[1]+=.18f*(read[1]-read[2]+read[3])+.09f*z;
 }
 if(f[4]>.0001f)e->tapeTail=SR*16;
 if(e->tapeTail){e->tapeTail--;
 // Unequally spaced heads, moving tape and lossy record amplifier.
 e->flutter=wrap(e->flutter+.000091f);
 float target=2800+4100*f[5];
 if(!e->head)e->head=target;
 e->head+=.00032f*(target-e->head);
 float d=e->head*(1+.00085f*f[7]*(sinf(e->flutter)+.12f*sinf(11*e->flutter)));
 float h1=tap(e->tape,65535,t,.37f*d),h2=tap(e->tape,65535,t,.641f*d),h3=tap(e->tape,65535,t,d);
 e->lp[1]+=.34f*(.25f*h1+.25f*h2+.5f*h3-e->lp[1]);
 e->tape[t&65535]=tanhf(send*f[4]*.1f+.094f*f[6]*e->lp[1]);
 pair[0]+=.48f*h1+.31f*h3;pair[1]+=.48f*h2+.31f*h3;
 }
 // Opposed stereo chorus, independently selectable pitch modulation.
 int mode=(int)p[SCANNER];
 if(mode){
 e->lfo=wrap(e->lfo+.000055f);
 float mod=sinf(e->lfo),vib=sinf(13*e->lfo);
 for(int c=0;c<2;c++){
  float*buf=e->scan[c];buf[t&2047]=pair[c];
  float bend=(mode&2)?rot[7]*3.2f*vib:0;
  float dry=(mode&2)?tap(buf,2047,t,110+bend):pair[c];
  float wet=tap(buf,2047,t,630+bend+(c?-1:1)*mod*rot[7]*6);
  e->last[c]+=.52f*(wet-e->last[c]);
  pair[c]=dry;
 }
 if(mode&1)for(int c=0;c<2;c++)pair[c]+=.047f*rot[7]*(e->last[c]-.7f*e->last[1-c]);
 }
 if(rot[0]<.0001f){*l=pair[0];*r=pair[1];output_board(e,l,r,t);return;}
 // Counter-rotating bass drum and horn with separate inertia.
 float hz=p[SPEED]>.5f?3+.6f*rot[3]:.3f+.11f*rot[2];
 float sum[2]={0};
 for(int c=0;c<2;c++)e->cross[c]+=.108f*(pair[c]-e->cross[c]);
 for(int j=0;j<2;j++){
  e->rpm[j]+=((j?hz:.81f*hz)-e->rpm[j])/(SR*(.035f+rot[4]*(j?.055f:.14f)));
  e->angle[j]=wrap(e->angle[j]+6.2831853f*e->rpm[j]/SR);
  for(int c=0;c<2;c++){
   float*buf=e->rotor[j][c];buf[t&1023]=j?pair[c]-e->cross[c]:e->cross[c];
   float phase=(j?1:-1)*e->angle[j]+(c?1:-1)*.15f*rot[5];
   sum[c]+=tap(buf,1023,t,55+(j?25:40)*sinf(phase))*(.85f+.29f*cosf(phase));
  }
 }
 *l=pair[0]+.1f*rot[0]*(sum[0]-pair[0]);*r=pair[1]+.1f*rot[0]*(sum[1]-pair[1]);
 output_board(e,l,r,t);
}
static void audio_block(void*v,int16_t*out,int n){
 Engine*e=v;Voice*s=&e->main;float target[COUNT],tg[8],tw[256];
 field(s,target,tg,tw);
 int mode=s->p[VOICES],limit=mode==1?2:8;
 while(n>0){
  int len=n>128?128:n;float mix[256]={0};int16_t tmp[256];
  if(mode==0||mode==2){
   single(s,tmp,len,target,tg,tw);
   for(int k=0;k<2*len;k++)mix[k]=tmp[k]/32767.f;
  }else{
   s->active=1;
   for(int i=0;i<limit;i++)if(e->age[i]){
    Voice*q=e->voices+i;
    single(q,tmp,len,target,tg,tw);
    float gain=limit==2?.64f:.35f;
    for(int k=0;k<len;k++){
     if(!q->gate&&q->stage==4)e->released[i]++;
     float fade=clamp(1-(float)e->released[i]/4410.f,0,1);
     for(int c=0;c<2;c++)mix[k*2+c]+=gain*fade*tmp[k*2+c]/32767.f;
    }
    if(e->released[i]>=4410)e->age[i]=0;
   }
  }
  for(int i=0;i<len;i++){
   returns(e,&mix[2*i],&mix[2*i+1]);
   for(int c=0;c<2;c++){
    float z=mix[2*i+c];
    // Leave headroom for reconstruction peaks and downstream processing.
    if(fabsf(z)>.52f)z=copysignf(.52f+.18f*tanhf((fabsf(z)-.52f)/.18f),z);
    out[2*i+c]=lrintf(z*32767);
   }
  }
  n-=len;out+=2*len;
 }
}
