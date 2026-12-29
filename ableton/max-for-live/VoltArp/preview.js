const vm=require('vm'),fs=require('fs')
let x,y,z,c,svg='<svg xmlns="http://www.w3.org/2000/svg" width="1856" height="336" viewBox="0 0 928 168">';
const g={init(){},redraw(){},set_source_rgba(...a){c='rgb('+a.slice(0,3).map(v=>Math.round(v*255)).join(',')+')'},rectangle(x,y,w,h){svg+='<rect x="'+x+'" y="'+y+'" width="'+w+'" height="'+h+'" fill="'+c+'"/>'},fill(){},select_font_face(){},set_font_size(n){z=n},text_measure(){return[0,0]},move_to(a,b){x=a;y=b},show_text(t){svg+='<text x="'+x+'" y="'+y+'" fill="'+c+'" font-size="'+z+'" text-anchor="middle" font-family="Menlo">'+t.replace(/</g,'&lt;')+'</text>'}};
let s={mgraphics:g};vm.runInNewContext(fs.readFileSync('volt_arp.js','utf8'),s);s.loadPatch(1);s.key(36,110);s.head=6;s.paint();process.stdout.write(svg+'</svg>')
