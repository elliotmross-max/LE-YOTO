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
page('Voice board','heat tracking poles cell ota triode',[0,0,0,0,0,0])
page('Power amp','power balance sag recovery iron presence master',[0,5,0,4,0,5,5])
page('Cabinet','cabinet mic distance room',[0,0,0,0])
meta[-4].update(type='enum',options=['Direct','Combo','Open back','Studio'])
page('Arpeggiator','latch arp order rate octaves gate swing',[0,0,0,3,1,5,0])
for m,options in zip(meta[-7:],[['Off','On'],['Off','On'],['Up','Down','Up down','Played','Random'],['1/4','1/8','1/8T','1/16','1/16T','1/32']]):
 m.update(type='enum',options=options)
meta[-3].update(type='int',min=1,max=4,step=1)
meta[-7]['name']='Hold'
meta[21]['name']='Env Hold'
levels['p4']['params'][1]['name']='Env Hold'
levels['p'+str(len(root)-1)]['params'][0]['name']='Hold'
root.insert(1,root.pop())
page('Rhythm','clock meter pulse_a pulse_b offset walk meet stride',[0,0,4,3,0,0,0,1])
for i,opts in [(0,['Free','Move','Weave']),(1,['4/4','3/8','5/8','7/8','9/8','11/8','13/8','15/8']),(6,['Merge','Hollow','Accent','Only'])]:
 meta[-8+i].update(type='enum',options=opts)
for i,lo,hi in [(2,1,16),(3,0,16),(4,-12,12),(5,-6,6),(7,1,8)]:
 meta[-8+i].update(type='int',min=lo,max=hi,step=1)
root.insert(2,root.pop())
for m in meta:
 if m["type"]=="float":m.pop("min",None)
 if m["type"]=="float" and m.get("default")==0:m.pop("default")
 if m['type']=='enum':
  for k in ['min','max','step']:m.pop(k,None)
# Appended last so that older saved states keep their field positions.
for key,name,default in [('saturate','Drive',3.5),('tube_bias','Bias',5),('parallel','Parallel',2.5),('squash','Squash',4)]:
 meta.append(dict(key=key,name=name,type='float',max=10,step=.1,default=default))
meta.append(dict(key='timing',name='Timing',type='enum',options=['Snap','Punch','Smooth','Auto Fast','Auto Mid','Auto Slow'],default=4))
meta.append(dict(key='big_air',name='Big Air',type='enum',options=['Off','Big','Air','Both'],default=3))
# Internal patch fields remain in their original serialization order.
# Both public interfaces use exactly this one list of 48 controls.
internal=meta
catalog={m['key']:m for m in internal}
catalog['glide']['name']='Morph Time'
for letter,name in zip('abcdefgh',['Shape','Dark','Focus','Contour','Pulse','Stack','Grit','Space']):catalog['slot_'+letter]['name']=name
catalog['voices']['extra_keys']=['slot_name_'+j for j in 'abcdefgh']
pages=[
 ('Voice','voices wave1 wave2 wave3 cutoff response attack decay'),
 ('Variations','slot_a slot_b slot_c slot_d slot_e slot_f slot_g slot_h'),
 ('Arpeggiator','latch arp order rate octaves gate swing glide'),
 ('Rhythm','clock meter pulse_a pulse_b offset walk meet stride'),
 ('Master','saturate tube_bias parallel squash timing big_air poles cabinet'),
 ('Returns','tank tape feedback rotary speed scanner intensity volume')]
root=[];levels={};meta=[]
for j,(name,words) in enumerate(pages):
 keys=words.split();assert len(keys)==8
 tag='g'+str(j)
 root.append(dict(level=tag,name=name))
 levels[tag]=dict(name=name,params=[dict(key=k,name=catalog[k]['name']) for k in keys],knobs=keys)
 meta.extend(catalog[k] for k in keys)
assert len(set(m['key'] for m in meta))==48
levels['root']=dict(name="LE-YOTO",list_param="preset",count_param="preset_count",name_param="preset_name",params=root,knobs=levels['g0']['knobs'])
assert len(set(m['key'] for m in meta))==48
def dump(x):return json.dumps(x,separators=(',',':'))
assert len(dump(meta))<8192
with open('controls.h','w') as f:
 print('enum {'+','.join(m['key'].upper() for m in internal)+',COUNT};',file=f)
 print('static const char *keys[]={'+','.join(dump(m['key']) for m in internal)+'};',file=f)
 print('static const float defaults[]={'+','.join(str(m.get('default',0)) for m in internal)+'};',file=f)
 print('static const int exposed[]={'+','.join(m['key'].upper() for m in meta)+'};',file=f)
 for k,v in [('chain',meta),('ui',dict(modes=None,levels=levels))]:print('static const char '+k+'[]='+dump(dump(v))+';',file=f)
