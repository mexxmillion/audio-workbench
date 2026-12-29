from pathlib import Path
import json,struct
template=next(Path('/Applications').glob('Ableton Live 12 Suite.app/Contents/App-Resources/Misc/Max MIDI Tools/Max MIDI Generator.amxd'))
raw=template.read_bytes()
doc=json.loads(raw[32:-1])
p=doc['patcher']
p.update(title='Prism Voices',openinpresentation=1,openrect=[0.,0.,152.,147.],rect=[60.,60.,480.,450.],description='Select chord tiles, then edit harmony and spacing.',parameters={'obj-7':['Voices','Voices',0]},dependency_cache=[dict(name='prism_voices.js',patcherrelativepath='.',type='TEXT',implicit=1)])
p['boxes']=[b for b in p['boxes'] if b['box'].get('text') in ('live.miditool.in','live.miditool.out')]
for b in p['boxes']:
 a=b['box']
 if a['id']=='obj-2':a.update(patching_rect=[20,20,160,22],numoutlets=3,outlettype=['','',''])
 else:a.update(patching_rect=[20,325,160,22])
p['boxes'].append(dict(box=dict(id='obj-7',maxclass='jsui',filename='prism_voices.js',numinlets=2,numoutlets=2,outlettype=['','bang'],patching_rect=[20,96,152,147],presentation=1,presentation_rect=[0,0,152,147],varname='Voices',parameter_enable=1,saved_attribute_attributes={'valueof':dict(parameter_longname='Voices',parameter_shortname='Voices',parameter_type=3,parameter_invisible=1)})))
p['lines']=[dict(patchline=dict(source=['obj-'+str(a),b],destination=['obj-'+str(c),d])) for a,b,c,d in [(2,1,7,1),(2,0,7,0),(7,0,1,0),(7,1,2,0)]]
data=json.dumps(doc,indent=1).encode()+b'\n\0'
Path('Prism Voices.amxd').write_bytes(raw[:28]+struct.pack('<I',len(data))+data)
