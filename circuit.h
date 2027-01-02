// Behavioral models, normalized sample units. No external IRs or sample files.
static void board_smooth(Engine*e){
 for(int j=HEAT;j<=ROOM;j++){
  if(j==CABINET)continue;
  e->board[j-HEAT]+=.0016f*((e->main.p[j]-defaults[j])-e->board[j-HEAT]);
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
