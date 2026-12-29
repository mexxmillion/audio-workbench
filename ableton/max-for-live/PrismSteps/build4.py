import json,struct,pathlib
P=pathlib.Path
t=P('/Applications/Ableton Live 12 Suite.app/Contents/App-Resources/Misc/Max Devices/Max MIDI Effect.amxd').read_bytes()
d=json.loads(t[32:-1])
p=d['patcher']
p.update(title='Prism Steps 4',devicewidth=954.,rect=[50.,100.,820.,580.],openinpresentation=1,boxes=[],lines=[],parameters={'obj-1':['Pattern','Pattern',0]},dependency_cache=[dict(name='prism_four.js',patcherrelativepath='.',type='TEXT',implicit=1)])
def add(i,s,x,y,ni=1,no=1,w=135):
 b=dict(id='obj-'+str(i),maxclass='newobj',text=s,patching_rect=[x,y,w,22],numinlets=ni,numoutlets=no,outlettype=['']*no)
 p['boxes'].append(dict(box=b))
 return b
b=add(1,'',20,175,1,3)
del b['text']
b.update(maxclass='jsui',filename='prism_four.js',patching_rect=[20,175,954,168],presentation=1,presentation_rect=[0,0,954,168],varname='Pattern',parameter_enable=1,saved_attribute_attributes={'valueof':dict(parameter_longname='Pattern',parameter_shortname='Pattern',parameter_type=3,parameter_invisible=1)})
add(2,'metro 32n @quantize 32n @active 1',20,10,2,1,240)
add(3,'t b b',20,45,1,2)
add(4,'transport',175,75,2,9,240)
add(5,'pack 0. 120. 0',20,110,3)
add(6,'f',20,75,2)
add(7,'unpack i i i',20,365,1,3)
add(8,'makenote 100 90',20,410,3,2)
add(9,'midiformat',20,490,7,2)
add(10,'midiout',20,540,1,0)
add(11,'midiin',280,410,1,1)
add(12,'pack i i',20,450,2)
add(13,'plugsync~',475,365,1,9,150)
add(14,'change',475,400)
add(15,'sel 0',475,435,1,2)
add(16,'stop',475,470,2)['maxclass']='message'
add(17,'stop',620,470,2)['maxclass']='message'
for a,c,o,i in [(1,9,1,0),(16,1,0,0),(1,17,2,0),(17,8,0,0),(13,14,0,0),(14,15,0,0),(15,16,0,0),(16,8,0,0),(2,3,0,0),(3,4,1,0),(4,6,7,1),(4,5,4,1),(4,5,6,2),(3,6,0,0),(6,5,0,0),(5,1,0,0),(1,7,0,0),(7,8,2,2),(7,8,1,1),(7,8,0,0),(8,12,1,1),(8,12,0,0),(12,9,0,0),(9,10,0,0),(11,10,0,0)]:
 p['lines'].append(dict(patchline=dict(source=['obj-'+str(a),o],destination=['obj-'+str(c),i])))
from preset_wiring import connect
connect(p,add,True)
raw=json.dumps(d,indent=2).encode()+b'\n\0'
P('Prism Steps 4.amxd').write_bytes(t[:28]+struct.pack('<I',len(raw))+raw)
