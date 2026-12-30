// Positive offsets delay B. Walk accumulates across cycles, in 24 PPQN ticks.
// Each pulse owns a transport-relative ID. Re-reading a beat cannot double-fire.
static const int rhythmMin[]={0,0,1,0,-12,-6,0,1};
static const int rhythmMax[]={2,7,16,16,12,6,3,8};
static void rhythm_set(Engine*e,int i,float f,const char*x){
 static const char*label[][8]={{"Free","Move","Weave"},{"4/4","3/8","5/8","7/8","9/8","11/8","13/8","15/8"},{"Merge","Hollow","Accent","Only"}};
 int j=i-CLOCK;
 if(i==CLOCK||i==METER||i==MEET)
  for(int k=0;k<=rhythmMax[j];k++)if(!strcmp(x,label[i==MEET?2:j][k]))f=k;
 f=roundf(clamp(f,rhythmMin[j],rhythmMax[j]));
 if(f==e->main.p[i])return;
 e->main.p[i]=f;
 if(i==CLOCK)rewind_arp(e);
}
static void locked(Engine*e,int16_t*out,int n,float bpm){
 float*p=e->main.p;
 double beat=beat_query?beat_query():-1;
 if(!isfinite(beat)||beat<0){
  if(e->clockLive)rewind_arp(e);
  audio_block(e,out,n);return;
 }
 double spb=SR*60./bpm;
 if(!e->clockLive||beat<e->clockEnd-.08||beat>e->clockEnd+.25){
  rewind_arp(e);e->clockLive=1;e->lastPulse[0]=e->lastPulse[1]=-1;
 }
 e->clockEnd=beat+n/spb;
 const double meters[]={4,1.5,2.5,3.5,4.5,5.5,6.5,7.5};
 const double rates[]={1,.5,1./3,.25,1./6,.125};
 int weave=p[CLOCK]==2;
 double period=weave?meters[(int)p[METER]]:2*rates[(int)p[RATE]];
 int pulses[2]={weave?(int)p[PULSE_A]:2,weave?(int)p[PULSE_B]:0};
 // Scan one cycle plus its edges. Schedule events at sample offsets in this block.
 int cursor=0;
 while(cursor<n){
  double now=beat+cursor/spb;
  long long cycle=(long long)floor(now/period);
  double next[2]={1e30,1e30};long long ids[2]={0};
  for(int lane=0;lane<2;lane++)if(pulses[lane]){
   double gap=period/pulses[lane];
   for(long long bar=cycle>0?cycle-1:0;bar<=cycle+1;bar++){
    double shift=lane?(p[OFFSET]+bar*p[WALK])/24.:0;
    shift-=gap*floor(shift/gap);
    for(int j=0;j<pulses[lane];j++){
     long long id=bar*16+j;
     if(id<=e->lastPulse[lane])continue;
     double delay=(j&1)?gap*.04*p[SWING]:0;
     double at=bar*period+j*gap+shift+fmin(delay,.95*(gap-shift));
     if(at<now-.005)continue;
     if(at<next[lane]){next[lane]=at;ids[lane]=id;}
    }
   }
  }
  double at=fmin(next[0],next[1]);
  int len=n-cursor;
  if(at<e->clockEnd){
   int delta=(int)llround((at-now)*spb);
   if(delta<=0){
    int hitA=next[0]-at<.5/spb,hitB=next[1]-at<.5/spb,both=hitA&&hitB;
    if(hitA)e->lastPulse[0]=ids[0];
    if(hitB)e->lastPulse[1]=ids[1];
    int meet=weave?(int)p[MEET]:0;
    if(!((meet==1&&both)||(meet==3&&!both))){
     arp_tick(e,bpm,both&&meet==2,hitB&&weave?(int)p[STRIDE]:1);
     double gap=period/(hitA?pulses[0]:pulses[1]);
     e->untilOff=(int)(spb*gap*(.05+.09*p[GATE]));
    }
    continue;
   }
   if(delta<len)len=delta;
  }
  if(e->untilOff&&e->untilOff<len)len=e->untilOff;
  audio_block(e,out+2*cursor,len);cursor+=len;
  if(e->untilOff){e->untilOff-=len;if(!e->untilOff)step_off(e);}
 }
}
