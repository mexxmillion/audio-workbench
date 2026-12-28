import glob,json,struct,pathlib
P=pathlib.Path
base=P(glob.glob('/Applications/Ableton*/Contents/App-Resources/Misc/Max Devices/Max Audio Effect.amxd')[0]).read_bytes()
out=P('../../ableton/max-for-live/SoundingsII');out.mkdir(exist_ok=True)
for verb,n in enumerate(['TideEchoII','MoonHallII']):
 js=n+'Panel.js'
 (out/js).write_text('var verb='+str(verb)+',data='+P(n+'.json').read_text()+';\n'+P('panel.js').read_text())
 a=json.loads(base[32:-1])['patcher']
 a.update(openinpresentation=1,devicewidth=800,openrect=[0,0,800,169],rect=[0,0,860,600],boxes=[],lines=[],dependency_cache=[dict(name=js,type='TEXT',implicit=1)],parameters={'obj-1':['Settings','Settings',0]},description=n+' inline stereo processor')
 def box(i,t,x,y,ni=1,no=1,**kw):
  b=dict(id='obj-'+str(i),maxclass='newobj',patching_rect=[x,y,320,22],text=t,numinlets=ni,numoutlets=no)
  b.update(kw);a['boxes'].append(dict(box=b));return b
 def link(i,o,j,k=0):a['lines'].append(dict(patchline=dict(source=['obj-'+str(i),o],destination=['obj-'+str(j),k])))
 b=box(1,'',10,10,maxclass='jsui',filename=js,presentation=1,presentation_rect=[0,0,800,169],varname='Settings',parameter_enable=1,saved_attribute_attributes=dict(valueof=dict(parameter_longname='Settings',parameter_shortname='Settings',parameter_type=3,parameter_invisible=1)))
 del b['text'];b['patching_rect']=[10,10,800,169]
 box(2,'plugin~',10,300,1,2);box(3,'vst~ 2 2 "'+str(P.home()/'Library/Audio/Plug-Ins/VST3'/(n+'.vst3'))+'"',10,360,2,8);box(4,'plugout~',10,490,2,0)
 box(5,'loadbang',460,195);box(6,'delay 500',460,225,2);box(7,'sync',460,255,2,maxclass='message')
 box(8,'unpack i f',12,205,1,2);box(9,'pack i f',12,245,2)
 link(5,0,6);link(6,0,7);link(7,0,1);link(1,0,8);link(9,0,3)
 for c in range(2):
  link(8,c,9,c);link(2,c,3,c);link(3,c,4,c)
  box(10+c,'peakamp~ 50',380+180*c,410,2);box(12+c,'prepend meter '+str(c),380+180*c,450)
  link(3,c,10+c);link(10+c,0,12+c);link(12+c,0,1)
 payload=json.dumps(dict(patcher=a)).encode()+b'\0'
 (out/(n+'.amxd')).write_bytes(base[:28]+struct.pack('<I',len(payload))+payload)
