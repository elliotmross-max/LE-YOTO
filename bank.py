import json,csv
bank=json.load(open('factory.json'))
cats='Bass|Pluck|Lead|Solo String|Solo Brass|Reed|Percussion|FX|Drone|Sequence|Pad|Keys|Bells|Brass|Strings|Organ|Choir|Atmosphere|Mallets|Stab'.split('|')
first='Blank Slate|Rung Bass|Needle Pluck|Open Fifth|Rosin Solo|Lone Horn|Hushed Reed|Hide Drum|Signal Fade|Long Shade|Clock Spire|Late Bloom|Chime Keys|Crystal Bell|Brass Ensemble|String Chorus|Drawbar Organ|Vellum Voices|Deep Horizon|Tapped Glass|Mallet Stab'.split('|')
swap=dict(zip('Silver Velvet Lunar Coral Copper Indigo Glass Dusk Pearl Opal Gold Cedar Ash Mist Neon Snow Amber Bronze Ivory Cobalt'.split(),'Sterling Satin Moonlit Reef Brass Violet Crystal Twilight Nacre Iris Gilt Pine Ember Haze Glow Frost Honey Sepia Bone Azure'.split()))
fields='osc1_freq osc1_shape osc1_sine_lvl osc1_ramp_lvl osc2_freq osc2_shape osc2_sq_lvl osc2_tri_lvl osc3_freq osc3_shape osc3_sq_lvl osc3_tri_lvl noise_lvl noise_colour ring_lvl filt_freq filt_resp main_level env_attack env_on env_decay env_off rev_lvl rev_mix filt_lvl env_sig_lvl env_trap_lvl out_ch1_lvl out_ch2_lvl out_ch1_pan out_ch2_pan master_vol range_h range_v'.split()
names=set()
with open('factory.h','w') as f,open('presets.csv','w') as c:
 w=csv.writer(c);w.writerow(['ID','Category','Move name','Original','Voice mode','Arp','Reverb','Delay'])
 print('static const struct {const char*name;float v[34];unsigned char pins[256];} patches[]={',file=f)
 for i,r in enumerate(bank):
  p=r['params'];o=r['presetName'];a,_,b=o.partition(' ')
  name=first[i] if i<21 else swap[a]+' '+b
  if name in names:name+=' II'
  assert name not in names and name!=o
  names.add(name)
  cat='Init' if not i else cats[i-1 if i<=20 else (i-21)//39]
  w.writerow([i,cat,name,o,'Poly' if p['poly_mode'] else 'Mono',int(p['arp_state']),r['reverbName'],r['delayName']])
  pins=[(0,1,1,2,3)[int(p[f'm{j}{k}'])] for j in range(1,17) for k in 'ABCDEFGHIJKLMNOP']
  print('{'+json.dumps(name)+',{'+','.join('%.9g'%p[k] for k in fields)+'},{'+','.join(map(str,pins))+'}},',file=f)
 print('};',file=f)
