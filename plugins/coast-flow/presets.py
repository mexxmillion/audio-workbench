import sys,glob
from pathlib import Path
import numpy as np
from pedalboard import load_plugin
dest=Path('../../build/coast-flow/package/Presets');dest.mkdir(exist_ok=True)
for title,values in [
 ('01 Coast to Hold',{}),
 ('02 Amber Rhythm',dict(clock='Fraction',filter='LP 12',resonance=35,cutoff_min_hz=300,cutoff_max_hz=6400,drive_max=44,level_min_db=-21,shape=10,skew=15,width=95,reverb_max=14,soft_clip=True)),
 ('03 Velvet Pulse',dict(clock='LFO',rate='1/8',shape=0,width=100,level_min_db=-15,reverb_min=28,reverb_max=3,decay_s=2.6,swing=18)),
 ('04 MIDI Plume',dict(clock='MIDI hit',length='1/8',velocity=70,key_track=25,shape=0,width=100,skew=8,curve=-15,filter='LP 12',cutoff_min_hz=210,cutoff_max_hz=8400,reverb_max=24)),
 ('05 Ghost Key',dict(trigger='Sidechain',threshold_db=-27,length='1/2 bar',filter='LP 12',cutoff_min_hz=400,cutoff_max_hz=11000,slowdown=50,drive_max=30,soft_clip=True)),
 ('06 Free Spin',dict(clock='LFO',timing='Free',speed_hz=10,shape=-45,width=97,curve=-20,level_min_db=-20,filter='Band',resonance=45,cutoff_min_hz=320,cutoff_max_hz=2800,mix=64))]:
 def fresh():return load_plugin(str(Path('../../build/coast-flow/package/Coast Flow.vst3').resolve()))
 p=fresh()
 for k,v in values.items():
  if k.startswith("cutoff_") and k.endswith("_hz"):p.parameters[k].raw_value=(v-30)/18970
  else:setattr(p,k,v)
 p(np.ones((2,512),np.float32)*.03,48000,reset=False)
 f=dest/(title+'.vstpreset');f.write_bytes(p.preset_data)
 q=fresh();q.preset_data=f.read_bytes()
 for k,v in values.items():
  got=getattr(q,k)
  if isinstance(v,bool):assert bool(got)==v;continue
  assert (str(got)==v if isinstance(v,str) else abs(float(got)-v)<.11),(k,v,got)
 print(title)
