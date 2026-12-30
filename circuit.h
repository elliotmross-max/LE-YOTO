// Behavioral models, normalized sample units. No external IRs or sample files.
static inline float triode_current(float v){
 // Soft grid cutoff and a three-halves plate-current curve.
 float u=.5f*(v+sqrtf(v*v+.055f));
 float i=u*sqrtf(u);
 return i/(1+.45f*i);
}
static void input_board(Engine*e,float*x){
 float *b=e->board;
 for(int j=HEAT;j<=ROOM;j++){
  float v=e->main.p[j];
  if(j==CABINET)continue;
  b[j-HEAT]+=.0016f*((v-defaults[j])-b[j-HEAT]);
 }
 float amount=.1f*b[TRIODE-HEAT];
 if(amount<.0001f)return;
 float idle=.8f+(e->fx[1]-5)*.12f;
 float zero=triode_current(idle),drive=1+3*amount;
 for(int c=0;c<2;c++){
  float y=(triode_current(idle+drive*x[c])-zero)/(1+.64f*amount);
  // AC coupling after the gain stage.
  e->dc[c]+=.0014f*(y-e->dc[c]);
  x[c]+=amount*(y-e->dc[c]-x[c]);
 }
}
// Resonant cone, near-field bass, mic voicing and early room reflections.
// Distance shifts the two reflection paths without detuning the direct signal.
static void cabinet(Engine*e,float*x,unsigned t){
 int id=(int)e->main.p[CABINET];
 float blend=0;
 for(int i=0;i<3;i++){
  e->cabMix[i]+=.0018f*((id==i+1)-e->cabMix[i]);
  blend+=e->cabMix[i];
 }
 if(blend<.0001f)return;
 const float *mix=e->cabMix;
 float bass=(.019f*mix[0]+.011f*mix[1]+.006f*mix[2])/blend;
 float treble=(.54f*mix[0]+.45f*mix[1]+.68f*mix[2])/blend;
 float ribbon=.1f*e->board[MIC-HEAT],dist=.1f*e->board[DISTANCE-HEAT];
 float room=.1f*e->board[ROOM-HEAT];
 float signal[2];
 for(int c=0;c<2;c++){
  float *m=e->cab[c];
  m[0]+=bass*(x[c]-m[0]);
  float hp=x[c]-m[0];
  m[1]+=.022f*hp-.014f*m[1]-.022f*m[2];m[2]+=.022f*m[1];
  float cone=hp+(.18f+.32f*(1-dist))*m[1];
  m[3]+=(treble-.16f*ribbon-.08f*dist)*(cone-m[3]);
  m[4]+=.53f*(m[3]-m[4]);m[5]+=.21f*(m[4]-m[5]);
  signal[c]=m[4]+(.48f-.64f*ribbon)*(m[4]-m[5])+.28f*ribbon*(1-dist)*m[0];
  e->air[c][t&2047]=signal[c];
 }
 for(int c=0;c<2;c++){
  float ref=.36f*tap(e->air[1-c],2047,t,245+dist*425+c*87)
           -.22f*tap(e->air[c],2047,t,585+dist*680-c*61)
           +.16f*tap(e->air[1-c],2047,t,1229+dist*473+c*107);
  x[c]+=blend*((1-.18f*dist)*signal[c]+room*ref-x[c]);
 }
}
static void output_board(Engine*e,float*l,float*r,unsigned t){
 float *p=e->board,x[2]={*l,*r};
 float power=.1f*p[POWER-HEAT],iron=.1f*p[IRON-HEAT];
 float load=fminf(2,.5f*(fabsf(*l)+fabsf(*r)));
 // Shared supply: fast discharge, slower adjustable recharge.
 float release=1/(SR*(.055f+.067f*(4+p[RECOVERY-HEAT])));
 e->charge+=(load-e->charge)*(load>e->charge?.003f:release);
 float rail=1/(1+.22f*p[SAG-HEAT]*e->charge);
 float balance=.068f*p[BALANCE-HEAT],master=1+.16f*p[MASTER-HEAT];
 for(int c=0;c<2;c++){
  float z=x[c]*rail;
  if(power>.0001f){
   float k=1+3.6f*power,u=k*z;
   // Differential pair. The two half cycles see opposite bias offsets.
   float positive=tanhf(.31f+u*(1+balance));
   float negative=tanhf(.31f-u*(1-balance));
   float pair=(positive-negative)*.55f/(1+1.24f*power);
   e->flux[c]+=.0012f*(pair-e->flux[c]);
   z+=power*(pair-e->flux[c]-z);
  }
  e->magnet[c]+=.014f*(z-e->magnet[c]);
  if(iron>.0001f){
   float core=e->magnet[c],k=1+5*iron;
   z+=iron*(tanhf(k*core)*(1+.4f*iron)/k-core);
  }
  e->presenceLP[c]+=.27f*(z-e->presenceLP[c]);
  x[c]=master*(z+.13f*p[PRESENCE-HEAT]*(z-e->presenceLP[c]));
 }
 cabinet(e,x,t);*l=x[0];*r=x[1];
}
