def connect(p,add,extended):
    ui=p['boxes'][0]['box']
    ui.update(numoutlets=5 if extended else 4,outlettype=['']*(5 if extended else 4))
    def wire(a,o,b,i=0):
        p['lines'].append(dict(patchline=dict(source=['obj-'+str(a),o],destination=['obj-'+str(b),i])))
    if not extended:wire(1,1,16)
    add(24,'cancelpreset',790,528,2)['maxclass']='message'
    wire(24,0,1)
    for i,name in enumerate(['savedialog TEXT','opendialog']):
        x=478+i*147
        add(18+i,'deferlow',x,500)
        add(20+i,name,x,530,1,3-i)
        add(22+i,'prepend '+['writepreset','readpreset'][i],x,560)
        wire(1,(3 if extended else 2)+i,18+i)
        wire(18+i,0,20+i)
        wire(20+i,0,22+i)
        wire(20+i,2-i,24)
        wire(22+i,0,1)
    # Embed the shared panel in each script so the device only needs one JS sidecar.
    from pathlib import Path
    script=Path(ui['filename'])
    marker='// Shared preset browser for Prism Steps'
    source=script.read_text()
    assert marker in source
    script.write_text(source.split(marker)[0]+Path('preset_panel.js').read_text())
