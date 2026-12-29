import json,struct,pathlib
P=pathlib.Path
t=P('/Applications/Ableton Live 12 Suite.app/Contents/App-Resources/Misc/Max Devices/Max MIDI Effect.amxd').read_bytes()
d=json.loads(t[32:-1])
p=d['patcher']
p.update(title='Volt Arp',devicewidth=928.,rect=[50.,100.,980.,600.],openrect=[0.,0.,928.,168.],openinpresentation=1,boxes=[],lines=[],parameters={'obj-1':['Sequence','Sequence',0]},dependency_cache=[dict(name='volt_arp.js',patcherrelativepath='.',type='TEXT',implicit=1)])
def add(i,s,x,y,ni=1,no=1,w=135):
 b=dict(id='obj-'+str(i),maxclass='newobj',text=s,patching_rect=[x,y,w,22],numinlets=ni,numoutlets=no,outlettype=['']*no)
 p['boxes'].append(dict(box=b));return b
b=add(1,'',16,175)
del b['text']
b.update(maxclass='jsui',filename='volt_arp.js',patching_rect=[16,175,928,168],presentation=1,presentation_rect=[0,0,928,168],varname='Sequence',parameter_enable=1,saved_attribute_attributes={'valueof':dict(parameter_longname='Sequence',parameter_shortname='Sequence',parameter_type=3,parameter_invisible=1)})
add(2,'metro 32n @quantize 32n @active 1',20,10,2,1,240)
add(3,'t b b',20,45,1,2)
add(4,'transport',175,75,2,9,240)
add(5,'pack 0. 120. 0',20,110,3)
add(6,'f',20,75,2)
add(7,'midiin',450,10)
add(8,'midiparse',450,45,1,7)
add(9,'prepend key',450,85)
add(10,'midiformat',20,410,7,2)
add(11,'midiout',20,470,1,0)
add(12,'plugsync~',700,15,1,9)
add(13,'change',700,48)
add(14,'sel 0',700,82,1,2)
add(15,'stop',700,115,2)['maxclass']='message'
add(16,'midiformat',320,410,7,2)
add(17,'prepend control',490,122)
for a,c,o,i in [(2,3,0,0),(3,4,1,0),(4,6,7,1),(4,5,4,1),(4,5,6,2),(3,6,0,0),(6,5,0,0),(5,1,0,0),(7,8,0,0),(8,9,0,0),(9,1,0,0),(1,10,0,0),(10,11,0,0),(12,13,0,0),(13,14,0,0),(14,15,0,0),(15,1,0,0),(16,11,0,0),(8,17,2,0),(17,1,0,0)]+[(8,16,j,j) for j in range(1,7)]:
 p['lines'].append(dict(patchline=dict(source=['obj-'+str(a),o],destination=['obj-'+str(c),i])))
raw=json.dumps(d,indent=2).encode()+b'\n\0'
P('Volt Arp.amxd').write_bytes(t[:28]+struct.pack('<I',len(raw))+raw)
