"""Run from the directory containing the probe arrays, passing output folder."""
import numpy as np,sys,pathlib
dest=pathlib.Path(sys.argv[1])
def read(j,d,s):
 x=np.load(f'{j}-{d}-{s}.npy').astype(float)
 n=2**19
 w=np.hanning(len(x))
 a=abs(np.fft.rfft(x*w,n))
 i=a[24:].argmax()+24
 l,m,r=np.log(a[i-1:i+2])
 freq=(i+.5*(l-r)/(l-2*m+r))*44100/n
 return x,freq
def harmonic(x,f):
 w=np.hanning(len(x))
 z=np.exp(-2j*np.pi*np.arange(len(x))*f/44100)
 a=x*w/w.sum()
 coeff=np.zeros(257,complex)
 for k in range(1,min(129,int(21600/f)+1)):
  a=a*z
  coeff[k]=a.sum()
 coeff*=np.exp(-1j*np.arange(257)*np.angle(coeff[1]))
 return coeff
data=np.zeros((6,3,8,513))
base=[];slopes=[]
with (dest/'calibration.csv').open('w') as log:
 print('source,dial,shape,frequency_Hz,rms_dBFS',file=log)
 for j in range(6):
  d=6 if j<4 else 8
  fs=[]
  for dial,s in [(d,5),(d-1 if d==6 else 9,5),(d+1 if d==6 else 10,5),(d,2),(d,8)]:
   x,f=read(j,dial,s)
   print(j,dial,s,round(f,4),round(20*np.log10(x.std()),3),sep=',',file=log)
   fs.append(f)
   if dial!=d:continue
   coeff=harmonic(x,f)
   for b in range(8):
    coeff[(128>>b)+1:]=0
    y=np.fft.irfft(coeff)*512
    data[j,(s-2)//3,b]=np.r_[y,y[0]]
  if j%2==0:
   base.append(fs[0])
   slopes.append(np.log2(fs[2]/(fs[1] if d==6 else fs[0]))/2)
with (dest/'waves.h').open('w') as h:
 for k,v in [('base',base),('slope',slopes)]:print('static const float '+k+'[]={'+','.join(map(str,v))+'};',file=h)
 print('static const float waves[6][3][8][513]={',file=h)
 for a in data:
  print('{',file=h)
  for b in a:
   print('{',file=h)
   for t in b:print('{'+','.join('%.8g'%v for v in t)+'},',file=h)
   print('},',file=h)
  print('},',file=h)
 print('};',file=h)
