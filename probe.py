from pedalboard import load_plugin
from mido import Message
import numpy as np
p=load_plugin('/Library/Audio/Plug-Ins/VST3/KNS Synth-E.vst3')
q=p.parameters
for k,v in q.items():
 if k.startswith('matrix_'):v.raw_value=0
keys=['osc_%d_%s_level'%(i,w) for i,w in [(1,'sine'),(1,'ramp'),(2,'square'),(2,'triangle'),(3,'square'),(3,'triangle')]]
for k in keys:q[k].raw_value=0
for col in 'ijk':q['matrix_'+col+'8'].raw_value=.25
for j,k in enumerate(keys):
 row=str([3,3,4,4,5,6][j])
 for col in 'ac':q['matrix_'+col+row].raw_value=.25
 q[k].raw_value=.6
 for dial,shape in [(6 if j<4 else 8,5),(5 if j<4 else 9,5),(7 if j<4 else 10,5),(6 if j<4 else 8,2),(6 if j<4 else 8,8)]:
  q[k[:6]+'frequency'].raw_value=dial/10
  q[k[:6]+'shape'].raw_value=shape/10
  x=p([Message('note_on',note=60,velocity=100,time=0)],duration=.6,sample_rate=44100,buffer_size=512)[0,4410:]
  np.save('%d-%d-%d'%(j,dial,shape),x)
  a=abs(np.fft.rfft(x*np.hanning(len(x)),262144))
  print(j,dial,shape,round(a.argmax()*44100/262144,2),round(float(x.std()),4),flush=True)
 q[k].raw_value=0
 for col in 'ac':q['matrix_'+col+row].raw_value=0
