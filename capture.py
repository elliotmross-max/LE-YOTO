from pedalboard import load_plugin
p=load_plugin('/Library/Audio/Plug-Ins/VST3/KNS Synth-E.vst3')
from pedalboard.io import AudioFile
from mido import Message
import json
sr=44100
params=p.parameters
def render(name,n):
    midi=[Message('note_on',note=n,velocity=100,time=0),Message('note_off',note=n,time=1.5)]
    x=p(midi,duration=2.5,sample_rate=sr,buffer_size=128)
    with AudioFile(name+'.wav','w',sr,2,bit_depth=24) as f:f.write(x)
    print(name,x.max(),params['program'])
json.dump({k:v.raw_value for k,v in params.items()},open('startup.json','w'),indent=2)
render('startup',60)
for k,v in params.items():
    if k.startswith('matrix_'):v.raw_value=0
for k,v in dict(matrix_a3=.25,matrix_c3=.25,matrix_i8=.25,osc_1_shape=.5,osc_1_ramp_level=0,osc_1_sine_level=.6).items():params[k].raw_value=v
for n in [48,60,69,72]:render('sine'+str(n),n)
