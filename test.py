import subprocess,wave,numpy as np,pathlib,os,tempfile
os.chdir(pathlib.Path(__file__).parent)
tmp=tempfile.TemporaryDirectory()
exe=tmp.name+'/test'
subprocess.run(['clang','-O2','-Wall','-I'+os.path.expanduser('~/schwung/src/host'),'test.c','-o',exe],check=True)
def play(**params):
 args=[exe]
 for k,v in params.items():args.extend([k,str(v)])
 data=subprocess.check_output(args)
 return np.frombuffer(data,dtype='<i2').reshape(-1,2)
def save(name,x):
 with wave.open(name+'.wav','wb') as f:
  f.setparams((2,2,44100,0,'NONE',''));f.writeframes(x.tobytes())
demo=[]
for j,k in enumerate(['sine','ramp','square2','triangle2','square3','triangle3']):
 for shape in [2,5,8]:
  x=play(**{'sine':0,k:6,'shape'+str(j//2+1):shape})
  assert abs(x.astype(float)).max()<32767 and not np.any(x[-100:])
  y=x[11025:55125,0]/32768.
  a=abs(np.fft.rfft(y*np.hanning(len(y)),524288))
  f=a.argmax()*44100/524288
  assert 1<f<1000
  print(k,shape,round(f,3),round(20*np.log10(y.std()),3))
  if shape==5:
   demo.append(x[:85000])
   if j==0:save('study60',x)
save('oscillators',np.concatenate(demo))
assert not play(matrix='0'*256).any()
for patch in [dict(dry1=0,filtered1=10,cutoff=5,response=7,sweep=1),dict(noise=2,sine=0),dict(square2=3,ring=4,matrix=''.join('1' if i in [36,53,120,121,195,176,178] else '0' for i in range(256))),dict(mix=6,spring=7)]:
 x=play(**patch);assert x.any() and abs(x.astype(float)).max()<32767
print('DSP checks passed')
for i in range(1,6):
 x=play(preset=i)
 print('preset',i,'peak',abs(x.astype(float)).max())
 assert x.any() and abs(x.astype(float)).max()<32767
