// Output stage: two-tube-family saturator, three-band FET compressor, limiter.
// Behavioral models informed by published descriptions, not circuit replicas.
#define MASTER_TRIM 2.5f
static inline float onepole(float hz){return 1-expf(-6.2831853f*hz/SR);}
static inline float soft(float x){return sat(x);}
// Pentode: cathode-biased, asymmetric. Triode: softer on one half cycle.
static inline float pentode(float v,float g,float a,float za){return soft(g*v+a)-za;}
static inline float triode(float v,float k){return v>=0?v/(1+k*v):v/(1-.45f*k*v);}
static void master_stage(Engine*e,float*l,float*r){
 Master*m=&e->out;float*p=e->main.p;
 if(!m->ready){for(int i=0;i<6;i++)m->sm[i]=p[SATURATE+i];m->ready=1;}
 if(!(e->tick&15)){
  for(int i=0;i<6;i++)m->sm[i]+=.03f*(fminf(10,p[SATURATE+i]+(i==0?e->main.send[3]:i==2?e->main.send[2]:0))-m->sm[i]);
  float d=.1f*m->sm[0],bias=m->sm[1];
  m->drive=d;
  m->boost=clamp((d-.6f)*2.5f,0,1);
  // Low bias: more gain and harmonics. High bias: darker and leaner.
  m->gp=(1+3.2f*d*d+.6f*d)*(1.3f-.06f*bias);
  m->a=.22f+.05f*(5-bias)*.5f;m->za=soft(m->a);
  m->k=.15f+.9f*d;
  // Level compensation at a fixed reference amplitude.
  const float ref=.3f;
  float hi=triode(pentode(ref,m->gp,m->a,m->za),m->k),lo=triode(pentode(-ref,m->gp,m->a,m->za),m->k);
  m->comp=2*ref/fmaxf(.05f,hi-lo);
  m->dark=onepole(18000*exp2f(-.22f*fmaxf(0,bias-5)));
 }
 float d=m->drive,par=.1f*m->sm[2],squash=.1f*m->sm[3];
 int timing=(int)p[TIMING],bigair=(int)p[BIG_AIR];
 float x[2]={*l*MASTER_TRIM,*r*MASTER_TRIM};
 float wet=fminf(1,d*10);
 for(int c=0;c<2;c++){
  float in=x[c];
  // Input transformer: the core saturates on low frequencies first.
  m->core[c]+=.021f*(in-m->core[c]);
  in+=wet*.8f*(soft(1.6f*m->core[c])/1.6f-m->core[c]);
  // Boost stage ahead of the gain pair pushes the top into the tubes.
  m->pre[c]+=.25f*(in-m->pre[c]);
  in+=1.4f*m->boost*(in-m->pre[c]);
  // Four points per sample through the tube pair, filtered before decimating.
  float y=0,prev=m->last[c];m->last[c]=in;
  for(int k=1;k<=4;k++){
   float v=triode(pentode(prev+.25f*k*(in-prev),m->gp,m->a,m->za),m->k)*m->comp;
   // Fourth-order Butterworth low-pass, 18 kHz at 176.4 kHz.
   for(int q=0;q<2;q++){
    float *z=m->bq[c][q];
    const float b0=q?.080799f:.063954f,a1=q?-1.304292f:-1.032362f,a2=q?.627489f:.288177f;
    float o=b0*v+z[0];z[0]=2*b0*v-a1*o+z[1];z[1]=b0*v-a2*o;v=o;
   }
   y=v;
  }
  y=x[c]+wet*(y-x[c]);
  // Parallel 12AX7: only the generated harmonics of the upper band are added.
  m->side[c]+=onepole(1400)*(x[c]-m->side[c]);
  float h=x[c]-m->side[c];
  float gen=(soft(3.5f*h+.55f)-soft(.55f))/2.55f-h;
  y+=par*1.4f*gen;
  m->air[c]+=.7f*(y-m->air[c]);
  y+=par*.55f*(y-m->air[c]);
  m->tone[c]+=m->dark*(y-m->tone[c]);y=m->tone[c];
  // Output transformer blocks the offset left by asymmetric stages.
  m->dc[c]+=.0014f*(y-m->dc[c]);x[c]=y-m->dc[c];
 }
 // Gentle 6 dB per octave splits: the three bands always sum back to the input.
 static const float atk[]={.0004f,.008f,.03f,.002f,.01f,.04f};
 static const float rel[]={.08f,.3f,1.f,.07f,.16f,.4f};
 float lowc=onepole(190),highc=onepole(3200),band[2][3],key[3]={0};
 for(int c=0;c<2;c++){
  m->xlo[c]+=lowc*(x[c]-m->xlo[c]);m->xhi[c]+=highc*(x[c]-m->xhi[c]);
  band[c][0]=m->xlo[c];band[c][2]=x[c]-m->xhi[c];band[c][1]=x[c]-band[c][0]-band[c][2];
  // Big keeps deep bass out of the low detector.
  m->big[c]+=onepole(110)*(band[c][0]-m->big[c]);
  for(int j=0;j<3;j++){
   float s=band[c][j];
   if(!j&&(bigair&1))s-=.8f*m->big[c];
   key[j]=fmaxf(key[j],fabsf(s));
  }
 }
 if(timing!=m->timing||!m->fa){
  m->timing=timing;
  m->fa=1-expf(-1/(SR*atk[timing]));m->fr=1-expf(-1/(SR*rel[timing]));
 }
 float slowa=1-expf(-1/(SR*.25f)),slowr=1-expf(-1/(SR*1.4f));
 for(int j=0;j<3;j++){
  m->env[j]+=(key[j]>m->env[j]?m->fa:m->fr)*(key[j]-m->env[j]);
  // Positions 4-6 are program dependent: sustained level releases slowly.
  m->slow[j]+=(key[j]>m->slow[j]?slowa:slowr)*(key[j]-m->slow[j]);
 }
 if(!(e->tick&7)){
  // Soft knee, no ratio control: the slope rises with level.
  float threshold=-3-29*squash;
  static const float offset[]={2,0,-4};
  for(int j=0;j<3;j++){
   float level=timing>2?fmaxf(m->env[j],.9f*m->slow[j]):m->env[j];
   float over=20*log10f(level+1e-6f)-threshold-offset[j];
   float gr=squash>.001f&&over>0?.86f*over*over/(over+9):0;
   float makeup=squash*(j==2?9.5f:8.f);
   m->want[j]=powf(10,(makeup-gr)/20);
   m->gr[j]=gr;
  }
 }
 float air=(bigair&2)?.12f+.5f*(1-powf(2,-m->gr[2]/6)):0;
 for(int j=0;j<3;j++){
  if(!m->gain[j])m->gain[j]=1;
  m->gain[j]+=.02f*(m->want[j]-m->gain[j]);
 }
 float peak=0;
 for(int c=0;c<2;c++){
  float y=band[c][0]*m->gain[0]+band[c][1]*m->gain[1]+band[c][2]*m->gain[2];
  m->open[c]+=.6f*(band[c][2]-m->open[c]);
  y+=air*m->gain[2]*(.35f*band[c][2]+(band[c][2]-m->open[c]));
  // FET gain element: slight even-order colour while it is working.
  y+=.012f*fminf(6,m->gr[1])*soft(y)*soft(y)*.35f;
  m->dc2[c]+=.0014f*(y-m->dc2[c]);x[c]=y-m->dc2[c];
  peak=fmaxf(peak,fabsf(x[c]));
 }
 // Linked limiter, ceiling about -0.4 dBFS.
 float need=peak>.955f?1-.955f/peak:0;
 if(need>m->limit)m->limit=need;else m->limit+=.00035f*(need-m->limit);
 *l=x[0]*(1-m->limit);*r=x[1]*(1-m->limit);
}
