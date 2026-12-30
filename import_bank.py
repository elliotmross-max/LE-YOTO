from pedalboard import load_plugin
p=load_plugin('/Library/Audio/Plug-Ins/VST3/KNS Synth-E.vst3')
import xml.etree.ElementTree as ET
def state():
 s=ET.fromstring(p.raw_state[8:].rstrip(b'\0')).findtext('IComponent')
 n,data=s.split('.',1)
 abc='.ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+'
 v=int.from_bytes(b'','little')
 buf=bytearray()
 bits=0
 for c in data:
  v|=abc.index(c)<<bits
  bits+=6
  if bits>=8:buf.append(v&255);bits-=8;v>>=8
 assert len(buf)==int(n)
 return buf
import json
bank=[]
prog=p.parameters['program']
for i in range(801):
 prog.raw_value=i/800
 b=state()
 root=ET.fromstring(b[8:8+int.from_bytes(b[4:8],'little')])
 assert int(root.get('program'))==i and root.get('presetName')==str(p.program),(i,root.attrib,p.program)
 bank.append(dict(root.attrib,params={e.get('id'):float(e.get('value')) for e in root}))
json.dump(bank,open('factory.json','w'))
