"""Generate harmonic-limited, peak-normalized oscillator banks."""
import numpy as np,json
t=np.arange(2048)/2048
s=lambda f:np.sin(2*np.pi*f)
x=s(t)
a={'Sine':x,'Triangle':2/np.pi*np.arcsin(x),'Saw Up':2*t-1,'Saw Down':1-2*t,'Square':np.sign(x),'Half Sine':np.maximum(x,0),'Rectified':abs(x),'Sine Squared':x*abs(x),'Soft Square':np.tanh(3*x),'Parabola':(2*t-1)**2,'Organ':x+.6*s(2*t)+.4*s(4*t),'Reed':x+.5*s(3*t)+.2*s(5*t),'Bell':x+.7*s(5*t)+.3*s(11*t),'Hollow':s(2*t)+.5*s(3*t),'Vocal':x+1.4*s(4*t)+s(7*t),'Strings':sum(s(i*t)/i**.6 for i in range(1,25))}
for d in [5,10,15,20,25,30,35,40,45]:
 a[f'Pulse {d}%']=(t<d/100).astype(float)
for n in [3,4,5,8,12,16,24,32]:
 a[f'Steps {n}']=np.floor(t*n)
for n in [2,3,4,5,7,9,12,16]:
 a[f'Fold {n}']=np.arcsin(np.sin(n*x))
 a[f'FM {n}']=s(t+.28*s(n*t))
 a[f'Sync {n}']=s(t*(n+.5))
 a[f'Phase {n}']=s(t**(1+n/4))
with open('shapes.h','w') as f:
 print('static const int16_t shapes[][8][513]={',file=f)
 for v in a.values():
  h=np.fft.rfft(v)[:257];h[0]=0
  print('{',file=f)
  for i in range(8):
   h[1+(128>>i):]=0
   y=np.fft.irfft(h)
   if abs(y).max()<1e-6:y=s(t[::4])
   y=np.rint(y*32760/abs(y).max()).astype(int)
   print('{'+','.join(map(str,np.r_[y,y[0]]))+'},',file=f)
  print('},',file=f)
 print('};',file=f)
json.dump(['Blend']+list(a),open('shape_names.json','w'))
