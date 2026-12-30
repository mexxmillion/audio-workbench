import json,glob,struct,sys
from pathlib import Path
devices=list(Path('../../build/coast-flow/Max/Coast Flow').glob('*.amxd'))
assert len(devices)==3
for f in devices:
 b=f.read_bytes();assert len(b)-32==struct.unpack('<I',b[28:32])[0]
 p=json.loads(b[32:-1])['patcher']
 nodes={x['box']['id']:x['box'] for x in p['boxes']}
 for l in p['lines']:
  a=l['patchline'];s,o=a['source'];d,i=a['destination']
  assert o<nodes[s]['numoutlets'] and i<nodes[d]['numinlets']
 if f.stem=='Coast Flow':
  controls=[n for n in nodes.values() if n.get('varname','').startswith('Flow_')]
  assert len(controls)==17 and all(n['parameter_enable'] and n['presentation'] for n in controls)
  assert sum(n.get('text','').startswith('live.remote~ @normalized 1') for n in nodes.values())==8
  for n in controls:
   v=n['saved_attribute_attributes']['valueof']
   if v['parameter_mmax']-v['parameter_mmin']>255:assert v['parameter_type']==0
 print(f,len(nodes),len(p['lines']))
if '--max-only' in sys.argv:sys.exit(0)
from pedalboard import load_plugin
import numpy as np
p=load_plugin(str(Path('../../build/coast-flow/package/Coast Flow.vst3').resolve()))
print(p.name,list(p.parameters)[:20])
p.trigger='Input'
a=p(np.ones((2,192000),np.float32)*.25,48000,buffer_size=513)
print(a.min(),a.max(),np.mean(a[:,110000:]))
assert a.min()<.01 and np.allclose(a[:,110000:],.25)
