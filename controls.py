import json
levels={}
meta=[]
root=[]
def page(name,keys,defaults):
 keys=keys.split()
 tag='p'+str(len(root))
 root.append(dict(level=tag,name=name))
 items=[]
 for k,d in zip(keys,defaults,strict=True):
  label=k.replace('_',' ').title()
  items.append(dict(key=k,name=label))
  meta.append(dict(key=k,name=label,type='float',min=0,max=10,step=.01 if 'tune' in k else .1,default=d))
 levels[tag]=dict(name=name,params=items,knobs=keys)
page('Oscillator 1','tune1 shape1 sine ramp',[6,5,6,0])
page('Oscillator 2','tune2 shape2 square2 triangle2',[6,5,0,0])
page('Oscillator 3','tune3 shape3 square3 triangle3',[8,5,0,0])
page('Colour','noise colour ring cutoff response sweep fm volume',[0,5,0,10,0,0,0,8])
page('Contour','attack hold decay repeat spring mix',[.2,0,3,10,5,0])
page('Routing','dry1 dry2 dry3 drynoise filtered1 filtered2 filtered3 filterednoise',[10,10,10,10,0,0,0,0])
page("Matrix","row column pin stick_x stick_y",[3,4,1,5,5])
for m,mx in zip(meta[-5:-2],[16,16,3]):m.update(type="int",min=int(mx==16),max=mx,step=1)
page('Motion','morph lfo_rate lfo_depth drift sub fifth fold width',[0,4,0,0,0,0,0,0])
page('Variations','slot_a slot_b slot_c slot_d slot_e slot_f slot_g slot_h',[0]*8)
page('XY Field','field_x field_y amount glide shuffle',[4.5,5,0,2,0])
meta[-5]['max']=9
for m in meta[-5:]:m['step']=.01
page('Voicing','voices wave1 wave2 wave3',[0]*4)
root.insert(0,root.pop())
for i,m in enumerate(meta[-4:]):
 opts=['MONO','DUO','PARA','POLY'] if not i else json.load(open('shape_names.json'))
 m.update(type='enum',options=opts)
meta[0]['extra_keys']=['matrix']+['slot_name_'+j for j in 'abcdefgh']
page('Tube and tape','drive bias tank damp tape time feedback wobble',[0,5,0,5,0,4,4,3])
page('Rotary','rotary speed slow fast acceleration spread scanner intensity',[0,0,2,6,4,7,0,4])
meta[-7].update(type='enum',options=['Slow','Fast'],max=1)
meta[-2].update(type='enum',options=['Off','Chorus','Vibrato','Both'],max=3)
for m in meta:
 if m["type"]=="float":m.pop("min",None)
 if m["type"]=="float" and m.get("default")==0:m.pop("default")
 if m['type']=='enum':
  for k in ['min','max','step']:m.pop(k,None)
levels['root']=dict(name="LE-YOTO",list_param="preset",count_param="preset_count",name_param="preset_name",params=root,knobs='sine ramp square2 triangle2 square3 triangle3 cutoff volume'.split())
def dump(x):return json.dumps(x,separators=(',',':'))
assert len(dump(meta))<8192
with open('controls.h','w') as f:
 print('enum {'+','.join(m['key'].upper() for m in meta)+',COUNT};',file=f)
 print('static const char *keys[]={'+','.join(dump(m['key']) for m in meta)+'};',file=f)
 print('static const float defaults[]={'+','.join(str(m.get('default',0)) for m in meta)+'};',file=f)
 for k,v in [('chain',meta),('ui',dict(modes=None,levels=levels))]:print('static const char '+k+'[]='+dump(dump(v))+';',file=f)
