// Rotary cabinet: mono tube amplifier, 800 Hz crossover, counter-rotating
// horn and drum with their own inertia, heard by two microphones.
static void leslie(Engine*e,float*l,float*r,unsigned t){
 float*rot=e->rot,*st=e->les,*p=e->main.p;
 float mix=.1f*rot[0];
 float in=.5f*(*l+*r);
 // Push-pull amplifier: odd harmonics with a little imbalance.
 float k=1.7f+.9f*mix;
 float amp=(sat(k*in*1.6f+.12f)-sat(.12f))/(k*1.35f);
 float a=.108f;
 st[0]+=a*(amp-st[0]);st[1]+=a*(st[0]-st[1]);
 float low=st[1],high=amp-low;
 // The horn driver has little output above 7 kHz.
 st[2]+=.62f*(high-st[2]);high=st[2];
 e->rotor[1][0][t&1023]=low;e->rotor[0][0][t&1023]=high;
 int fast=p[SPEED]>.5f;
 const float target[2][2]={{.8f,6.7f},{.67f,5.7f}};
 const float rise[2]={.4f,1.9f},fall[2]={.6f,1.7f};
 for(int j=0;j<2;j++){
  float goal=target[j][fast];
  e->rpm[j]+=(goal-e->rpm[j])/(SR*(goal>e->rpm[j]?rise[j]:fall[j]));
  e->angle[j]=wrap(e->angle[j]+6.2831853f*e->rpm[j]/SR);
 }
 float out[2];
 for(int c=0;c<2;c++){
  float mic=c?1.25f:-1.25f;
  float h=e->angle[0]+mic,d=-e->angle[1]+mic;
  float face=cosf(h),toward=.5f+.5f*face;
  // Path length gives Doppler; the beam gives level and brightness changes.
  float direct=tap(e->rotor[0][0],1023,t,45+22*(1-face));
  float wall=tap(e->rotor[0][0],1023,t,173+22*(1-cosf(h+2.3f)));
  st[3+c]+=(.2f+.7f*toward*toward)*(direct-st[3+c]);
  float horn=st[3+c]*(.35f+1.05f*toward*toward)+.22f*wall*(.6f+.4f*cosf(h+2.3f));
  float drum=tap(e->rotor[1][0],1023,t,60+7*(1-cosf(d)))*(.78f+.34f*cosf(d));
  out[c]=1.35f*(horn+drum);
 }
 *l+=mix*(out[0]-*l);*r+=mix*(out[1]-*r);
}
