import glob,json,struct,pathlib
P=pathlib.Path
out=P('../../build/coast-flow/Max/Coast Flow')
out.mkdir(exist_ok=True,parents=True)
for name,midi,width in [('Coast Flow',False,914),('Coast Link',True,176),('Coast Key',False,176)]:
 base=P(glob.glob('/Applications/Ableton*/Contents/App-Resources/Misc/Max Devices/Max '+('MIDI' if midi else 'Audio')+' Effect.amxd')[0]).read_bytes()
 a=json.loads(base[32:-1])['patcher']
 a.update(openinpresentation=1,devicewidth=width,openrect=[0,0,width,169],rect=[0,0,1350,1030],boxes=[],lines=[],dependency_cache=[],parameters={},description=name,title=name)
 def box(i,t,x,y,ni=1,no=1,**kw):
  b=dict(id='obj-'+str(i),maxclass='newobj',patching_rect=[x,y,145,22],text=t,numinlets=ni,numoutlets=no)
  b.update(kw);a['boxes'].append(dict(box=b));return b
 def link(i,o,j,k=0):a['lines'].append(dict(patchline=dict(source=['obj-'+str(i),o],destination=['obj-'+str(j),k])))
 if name=='Coast Flow':
  js='coast_flow.js'
  (out/js).write_text('var spec='+P('spec.json').read_text()+';\n'+P('panel.js').read_text())
  a.update(dependency_cache=[dict(name=js,type='TEXT',implicit=1,patcherrelativepath='.'),dict(name='plcoastflow~.mxo',type='iLaX',implicit=1,patcherrelativepath='.')],parameters={'obj-1':['Settings','Settings',0]})
  b=box(1,'',10,10,1,3,maxclass='jsui',filename=js,presentation=1,presentation_rect=[0,0,width,169],varname='Settings',parameter_enable=1,saved_attribute_attributes=dict(valueof=dict(parameter_longname='Settings',parameter_shortname='Settings',parameter_type=3,parameter_invisible=1)))
  del b['text'];b['patching_rect']=[10,10,width,169]
  box(2,'plugin~',10,340,1,2);box(3,'plcoastflow~',10,425,3,3);box(4,'plugout~',10,535,2,0)
  for i in range(2):link(2,i,3,i);link(3,i,4,i)
  link(1,0,3)
  box(5,'live.thisdevice',950,20,1,3);box(6,'delay 300',950,55,2);box(7,'sync',950,90,2,maxclass='message')
  link(5,0,6);link(6,0,7);link(7,0,1)
  box(8,'plugsync~',10,208,1,9)
  for i,(o,k) in enumerate([(0,'play'),(4,'signature'),(5,'spb'),(6,'position')]):
   box(9+i,'prepend '+k,10+158*i,262);link(8,o,9+i);link(9+i,0,3)
  box(70,'dspstate~',960,206,1,4)
  for i,(src,o,key) in enumerate([(70,1,'sampleRate'),(8,5,'beatSamples'),(8,4,'signature')]):
   box(71+i,'prepend '+key,1155,245+i*35);link(71+i,0,1)
   box(74+i,'zl.change' if i==2 else 'change 0.',1000,245+i*35,1,2 if i==2 else 3);link(src,o,74+i);link(74+i,0,71+i)
  box(13,'receive plcoastnotes',680,208);box(14,'prepend note',680,260);box(15,'prepend played',845,260)
  for j in [14,15]:link(13,0,j)
  link(14,0,3);link(15,0,1)
  box(16,'receive~ plcoastkey',245,340);link(16,0,3,2)
  box(17,'snapshot~ 33',224,463,2);box(18,'prepend meter',224,505);link(3,2,17);link(17,0,18);link(18,0,1)
  for i in [1,2]:
   box(19+i,'route slot0 slot1 slot2 slot3 slot4 slot5 slot6 slot7',450,370+40*i,1,9);link(1,i,19+i)
  for j in range(8):
   x=10+320*(j%4);y=600+(j//4)*200;k=30+j*4
   box(k,'unpack f f',x,y,1,2);link(20,j,k)
   box(k+1,'*~ 1.',x,y+36,2);box(k+2,'+~ 0.',x,y+72,2)
   link(3,2,k+1);link(k,0,k+1,1);link(k,1,k+2,1);link(k+1,0,k+2)
   box(k+3,'live.remote~ @normalized 1',x,y+110,2,1,saved_object_attributes=dict(_persistence=1,normalized=1,smoothing=1.0))
   link(k+2,0,k+3);link(21,j,k+3,1)
 else:
  if midi:
   box(1,'midiin',10,200);box(2,'midiout',10,320,1,0);link(1,0,2)
   box(3,'midiparse',200,240,1,8);link(1,0,3)
   box(4,'send plcoastnotes',200,300,1,0);link(3,0,4)
  else:
   box(1,'plugin~',10,200,1,2);box(2,'plugout~',10,320,2,0)
   box(3,'+~',210,240,2);box(4,'send~ plcoastkey',210,310,1,0)
   for i in range(2):link(1,i,2,i);link(1,i,3,i)
   box(5,'*~ 0.5',210,275,2);link(3,0,5);link(5,0,4)
  for i,t in enumerate([name.upper(),('Sends notes to all Coast Flow devices in MIDI mode. Place before the synth.' if midi else 'Sends audio to all Coast Flow sidechain inputs. Place after the sound source.'),'Signal passes through.']):
   box(50+i,t,6,4+i*50,1,0,maxclass='comment',presentation=1,presentation_rect=[6,[6,38,134][i],165,[26,92,30][i]],fontsize=[16,13,11][i],textcolor=[.33,.94,.85,1] if not i else [.92,.94,1,1],linecount=[1,5,1][i])
 payload=json.dumps(dict(patcher=a)).encode()+b'\0'
 (out/(name+'.amxd')).write_bytes(base[:28]+struct.pack('<I',len(payload))+payload)
