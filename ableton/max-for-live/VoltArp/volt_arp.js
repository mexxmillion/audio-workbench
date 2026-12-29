// Volt Arp • Max for Live. All UI coordinates are in device pixels.
inlets=1;outlets=1;
var g=mgraphics;g.init();g.relative_coords=0;g.autofill=0;
var ctx=this,notes=[],down=[],velocity={},pending=[],offTask=null,voice=-1,carry=false;
var head=-1,lastTick=-1,cursor=0,previous=-1,drag=null,undoState=null,page=0,lane=1;
var mode=0,rate=1,len=16,swing=10,latch=0,patch=0,steps=[],dirty=0,transpose=0;
var modes=['Bass','Up','Down','Bounce','Scatter'],rates=['1/8','1/16','1/32'];
var params=['Velocity','Repeat','Slide','Gate','Same','Chance','Late'];
var limits=[[1,127],[1,4],[0,1],[8,400],[0,1],[0,100],[0,35]];
var palette=0,flavours=['FIFTH','MINOR','DARK','ACID','MAJOR','OCTAVE'],jumps=[[7,19],[3,15],[5,10],[1,13],[4,16],[10,15]];
function flavour(n){
 palette=n;offsets[3]=jumps[n][0];offsets[5]=jumps[n][1];rows[2]='+'+offsets[3];rows[0]='+'+offsets[5];
}
var offsets=[0,-12,0,7,12,19],rows=['+19','+12','+7','ROOT','-12'];
// pitch cells, order, swing, repeated hits, slides, reuse base, velocity accents
var presets=[
 ['Relay 01','0204202030242024',0,12,[6,12],[3,10],[4,11],[1,4,8,14]],
 ['Acid Teeth','2403204023034204',0,17,[1,6,13],[0,3,8,11,15],[1,4,9],[0,4,8,11,15]],
 ['Kick Pocket','0024022000240232',0,6,[2,10],[5,13],[],[2,6,10,14]],
 ['Split Rail','2042020420302402',1,11,[3,10],[2,12],[2,3,7,13],[0,5,10,15]],
 ['Low Orbit','1220102210201420',3,14,[7,14],[0,6,13],[2,7],[1,6,10,14]],
 ['Glass Steps','2202042022204020',2,0,[5,10],[5,9],[1,9,10],[0,5,8,12]],
 ['Afterglow','2020420202302240',3,21,[7,13],[4,12],[2,7,14],[0,4,9,12]],
 ['Three Wire','204204203204',1,9,[5,11],[2,8],[3,6],[0,3,6,9]],
 ['Broken Neon','0204302020402302',4,24,[3,6,15],[1,12],[4,10],[1,6,10,13]],
 ['Chrome Run','22040202230422042020240220432022',1,8,[1,12,18,30],[7,11,15,20,26],[1,7,13,20,24,31],[0,5,11,16,20,27]],
 ['Tunnel 15','202420120420232',0,16,[6,12],[2,12],[4,9],[0,4,7,12]],
 ['Blank','0000000000000000',0,0,[],[],[],[]]
];
// User-provided piano rolls. Each tuple is a sixteenth index, semitone offset,
// length in sixteenths and estimated velocity. Audition pitches use Live's bass register.
var photos=[
 ['Naxos',43,[[1,0,1,48],[2,12,2,91],[5,0,1,48],[6,12,1,65],[7,0,1,76],[9,12,1,48],[10,12,1,100],[11,10,1,124],[14,12,1,80],[15,0,1,69]]],
 ['Archon',41,[[1,0,1,51],[2,12,1,114],[3,12,1,117],[5,0,1,51],[6,12,1,117],[7,12,1,124],[9,0,1,51],[10,12,1,114],[11,12,1,117],[13,0,1,51],[14,12,1,117],[15,12,1,124]]],
 ['Medusa',44,[[0,0,1,107],[1,0,2,114],[3,0,1,104],[6,0,2,110],[8,0,1,104],[9,0,2,124],[11,0,1,107],[14,0,2,114]]],
 ['Colossus',41,[[2,0,1,93],[3,12,1,114],[5,12,1,48],[6,0,1,83],[7,12,1,124],[9,12,1,48],[10,0,1,104],[11,15,1,110],[13,10,2,48],[15,12,1,103]]],
 ['Apollo',45,[[1,12,1,93],[2,0,1,79],[3,0,1,76],[5,0,1,93],[6,12,1,93],[7,0,1,76],[9,12,1,121],[10,0,1,86],[11,12,1,86],[13,0,1,83],[14,12,1,100],[15,0,1,79]]],
 ['Pyre',43,[[1,0,1,110],[2,0,1,117],[3,12,1,110],[5,0,1,110],[6,12,1,117],[7,0,1,97],[9,0,1,107],[10,0,1,107],[11,12,1,121],[13,0,1,104],[14,12,2,124]]],
 ['Cerberus',43,[[0,0,1,86],[1,0,1,93],[2,0,1,93],[3,12,1,117],[4,12,1,90],[5,0,1,93],[6,10,1,117],[7,0,1,97],[8,0,1,86],[9,0,1,93],[10,0,1,93],[11,12,1,124],[12,12,1,107],[13,0,1,93],[14,10,1,114],[15,0,1,97]]],
 ['Akkad',44,[[0,0,1,110],[1,0,1,110],[2,0,1,110],[3,0,1,110],[4,0,2,110],[6,0,2,110],[8,0,2,110],[10,0,2,110]]],
 ['Basalt',39,[[0,0,4,110],[4,0,2,110],[7,0,3,110],[10,0,2,110]]]
];
var picker=false,previewing=false,order=[12,13,14,15,16,17,18,19,20,0,1,2,3,4,5,6,7,8,9,10,11];
for(var bankIndex=0;bankIndex<photos.length;bankIndex++)presets.push([photos[bankIndex][0]]);
// Pitch row digits, palette, swing, outgoing slides, accents, doubles, long gates.
var acid=[
 ['Acid Flux','2302402240232042',3,4,[0,3,7,11,14],[0,3,7,10,14],[6],[1,8]],
 ['Rubber Dub','2024023022024032',0,13,[2,5,11,14],[0,3,6,9,12],[8],[0,12]],
 ['Night Coil','2232020422302403',1,2,[1,2,7,9,12,15],[0,2,7,10,13],[],[5]],
 ['Pulse Lock','0242024202320242',2,9,[1,6,9,14],[2,5,10,13],[3,11],[]],
 ['Hot Wire','2023420320243024',3,0,[2,3,7,10,11,15],[0,4,7,11,14],[8],[0]],
 ['Low Spring','2204203024202232',0,18,[3,8,9,13,14],[1,4,8,12,14],[6],[4,10]],
 ['Soft Reset','2032024202240234',1,6,[2,5,6,10,13,14,15],[0,5,9,13],[],[0,7]]
];
for(bankIndex=0;bankIndex<acid.length;bankIndex++){presets.push([acid[bankIndex][0]]);order.push(21+bankIndex)}
function acidPatch(f){
 flavour(f[2]);steps=[];mode=page=dirty=transpose=0;rate=1;len=16;swing=f[3];
 for(var i=0;i<32;i++){
  var pitch=Number(f[1].charAt(i))||0;
  steps.push([pitch,has(f[5],i)?122:82+i*7%19,has(f[6],i)?2:1,+has(f[4],i),has(f[7],i)?155:[52,38,72,47][i%4],0,100,0]);
 }
}
function previewKey(){return patch>=21?36:patch>=12?photos[patch-12][1]:36}
function audition(){
 clearVoice();previewing=!previewing;
 notes=previewing?[previewKey()]:down.slice().sort(function(a,b){return a-b});
 if(previewing)velocity[previewKey()]=110;
 g.redraw();
}
function selectPatch(k){
 var active=previewing;edit();clearVoice();loadPatch(k);picker=false;
 if(active){notes=[previewKey()];velocity[previewKey()]=110}
 changed();
}
function photo(k){
 var f=photos[k];flavour(5);steps=[];mode=0;rate=1;len=16;page=dirty=swing=transpose=0;
 for(var i=0;i<32;i++)steps.push([0,96,1,0,100,0,100,0]);
 for(i=0;i<f[2].length;i++){
  var e=f[2][i];steps[e[0]]=[e[1]==0?2:offsets.indexOf(e[1]),e[3],1,0,100*e[2],0,100,0];
 }
}
function clamp(n,l,h){return Math.max(l,Math.min(h,n))}
function has(a,i){return a.indexOf(i)>=0}
function loadPatch(k){
 patch=(k+presets.length)%presets.length;if(patch>=21){acidPatch(acid[patch-21]);return}if(patch>=12){photo(patch-12);return}flavour([0,3,0,0,2,4,1,0,2,1,3,0][patch]);var p=presets[patch];steps=[];mode=p[2];rate=1;len=p[1].length;swing=p[3];page=dirty=0;transpose=0;
 for(var i=0;i<32;i++)steps.push([Number(p[1].charAt(i))||0,has(p[7],i)?124:86+(i*7)%16,has(p[4],i)?2:1,+has(p[5],i),i%3?56:74,+has(p[6],i),100,0]);
 if(patch==1){steps[13][2]=3;steps[4][7]=8}
 if(patch==8){steps[15][6]=55;steps[6][7]=14}
 if(patch==9)steps[30][2]=3;
}
loadPatch(12);
function getvalueof(){
 var a=[11,patch,mode,rate,len,swing,latch,transpose,dirty];
 for(var i=0;i<32;i++)a=a.concat(steps[i]);a.push(palette);return a;
}
function restore(a){
 if(a.length!=266||a[0]!=11)return;
 clearVoice();flavour(a[265]);patch=a[1];mode=a[2];rate=a[3];len=a[4];swing=a[5];latch=a[6];transpose=a[7];dirty=a[8];page=0;
 for(var i=0;i<32;i++)steps[i]=a.slice(9+i*8,17+i*8);
 if(previewing){notes=[previewKey()];velocity[previewKey()]=110}else if(!latch)notes=down.slice().sort(function(a,b){return a-b});g.redraw();
}
function setvalueof(){restore(arrayfromargs(arguments))}
function edit(){undoState=getvalueof();dirty=1}
function changed(){notifyclients();g.redraw()}
function later(ms,fn){
 var t=new Task(function(){var k=pending.indexOf(t);if(k>=0)pending.splice(k,1);try{fn()}finally{t.freepeer()}},ctx);
 pending.push(t);t.schedule(Math.max(1,ms));return t;
}
function cancel(t){var i=pending.indexOf(t);if(i>=0){pending.splice(i,1);t.cancel();t.freepeer()}}
var tail=-1,tailTask=null;
function endTail(){if(tail>=0)outlet(0,[tail,0]);tail=-1;tailTask=null}
function silence(){cancel(tailTask);endTail();if(voice>=0)outlet(0,[voice,0]);voice=-1;offTask=null;carry=false}
function clearVoice(){while(pending.length)cancel(pending[0]);silence();cursor=0;previous=-1;head=lastTick=-1}
function stop(){previewing=false;clearVoice();notes=[];down=[];velocity={};g.redraw()}
function notifydeleted(){stop()}
function control(cc,v){if(cc==120||cc==123)stop()}
function key(p,v){
 if(previewing&&v>0){previewing=false;clearVoice();notes=[];down=[]}
 if(previewing)return;
 var i=down.indexOf(p),j=notes.indexOf(p);
 if(v>0){
  if(!down.length){notes=[];cursor=0;previous=-1}
  if(i<0)down.push(p);
  if(!has(notes,p))notes.push(p);
  notes.sort(function(a,b){return a-b});velocity[p]=v;
 }else{
  if(i>=0)down.splice(i,1);if(!latch&&j>=0)notes.splice(j,1);
  if(!notes.length)clearVoice();
 }
 g.redraw();
}
function base(reuse){
 if(reuse&&has(notes,previous))return previous;
 var n=notes.length,j=cursor%n;
 if(mode==0)j=0;
 if(mode==2)j=n-1-j;
 if(mode==3&&n>1)j=n-1-Math.abs((cursor%(2*n-2))-(n-1));
 if(mode==4)j=Math.floor(Math.random()*n);
 cursor++;previous=notes[j];return previous;
}
function fire(p,v,ms,slide){
 cancel(offTask);cancel(tailTask);endTail();
 if(voice>=0&&(!carry||voice==p))silence();
 outlet(0,[p,v]);
 if(voice>=0){tail=voice;tailTask=later(Math.min(10,ms*.5),endTail)}
 voice=p;carry=slide;offTask=later(ms,silence);
}
function delayAt(n){return ((n%2?swing:0)+steps[n%len][7])*.01}
function hit(p,v,time,dur,link){
 function play(){fire(p,v,dur,link)}
 if(time>.01)later(time,play);else play();
}
function list(t,bpm,run){
 if(!run||t<0){if(head>=0||pending.length)stop();return}
 var q=Math.round(t/60),div=[4,2,1][rate];
 if(q%div)return;
 var n=q/div;if(n==lastTick)return;
 if(lastTick>=0&&n!=lastTick+1)clearVoice();
 lastTick=n;head=n%len;g.redraw();
 if(!notes.length)return;
 var s=steps[head];if(!s[0]||Math.random()*100>=s[6])return;
 var b=base(s[5]),pitch=clamp(b+offsets[s[0]]+transpose*12,0,127);
 var unit=7500*div/Math.max(1,bpm),start=delayAt(n),span=1+delayAt(n+1)-start;
 var width=unit*span/s[2],vel=clamp(Math.round(s[1]*(.55+.45*velocity[b]/110)),1,127);
 if(patch>=21||patch==1)vel=s[1]>=110?Math.max(112,vel):Math.min(108,vel);
 for(var j=0;j<s[2];j++){
  var leg=s[3]&&j==s[2]-1&&steps[(head+1)%len][0];
  hit(pitch,Math.max(1,vel-j*10),unit*start+j*width,leg?width+12:Math.max(2,(s[2]==1&&s[4]>=100?unit*s[4]/100-2:Math.min(width-2,width*s[4]/100))),leg);
 }
}
var mint=0x8df9cc,gold=0xffbf62,pale=0xeaf0f1,dim=0x9baaba,ink=0x10151c,bg=0x1c2530,coral=0xff8073;
function col(c){g.set_source_rgba(((c>>16)&255)/255,((c>>8)&255)/255,(c&255)/255,1)}
function box(x,y,w,h,c){col(c);g.rectangle(x,y,w,h);g.fill()}
function txt(s,x,y,c,z){s=String(s);g.select_font_face('Menlo');g.set_font_size(z||10);col(c);g.move_to(x-g.text_measure(s)[0]/2,y);g.show_text(s)}
function btn(x,y,w,h,s,on){box(x,y,w,h,on?mint:0x26313e);txt(s,x+w/2,y+h/2+3.4,on?ink:pale,10)}
function pitchName(p){return 'C C# D D# E F F# G G# A A# B'.split(' ')[p%12]+(Math.floor(p/12)-2)}
function paint(){
 box(0,0,928,168,ink);
 for(var k=0;k<4;k++)box(9+5*k,17-k*3,3,5+k*3,k==3?gold:mint);
 txt('VOLT ARP',68,20,mint,14);
 btn(114,5,22,22,'<');box(138,5,127,22,0x37342b);txt(presets[patch][0]+(dirty?' *':'')+'  v',202,20,gold,11);btn(267,5,22,22,'>');
 btn(298,5,84,22,modes[mode]+' +');btn(386,5,58,22,rates[rate]);btn(448,5,78,22,'Loop '+len);btn(530,5,86,22,'Swing '+swing);
 btn(620,5,73,22,'Oct '+(transpose>0?'+':'')+transpose);btn(697,5,69,22,'Latch',latch);
 btn(770,5,58,22,'Undo');btn(832,5,87,22,'PANIC');
 btn(8,31,97,18,previewing?'STOP '+pitchName(previewKey()):notes.length?pitchName(notes[0])+' x'+notes.length:'PLAY '+pitchName(previewKey()),previewing);
 for(var r=0;r<5;r++){
  var y=48+13*r;
  txt(rows[r],84,y+10,r==3?gold:dim,10);
  box(101,y+5,8,2,r==3?gold:0x405065);
 }
 btn(8,52,48,24,'1-16',page==0);btn(8,80,48,24,'17-32',page==1);
 for(var j=0;j<16;j++){
  var i=page*16+j,x=114+42*j,s=steps[i],on=i<len,now=i==head;
  txt(i+1,x+20,43,now?mint:!on?0x435060:j%4?dim:pale,10);
  for(r=0;r<5;r++)box(x,48+13*r,40,12,!on?0x151b22:now?0x38534e:r==3?0x37414e:Math.floor(j/4)%2?0x212d39:0x283644);
  if(s[0]){
   y=48+(5-s[0])*13;
   var c=!on?0x535969:s[1]>=110?gold:mint;
   for(k=0;k<s[2];k++)box(x+1+k*39/s[2],y+1,Math.max(3,Math.round(37*Math.min(100,s[4])/100/s[2])),10,c);
   if(s[3])box(x+28,y+5,15,3,coral);
   if(s[5])box(x+34,y+1,4,3,pale);
  }
  var val=lane==7?+(s[1]>=110):s[lane+1],h=lane==7?1:limits[lane][1];
  box(x,116,40,20,bg);box(x,134,Math.round(40*val/h),2,on&&s[0]?mint:0x465463);
  txt(h==1?(val?'ON':'-'):lane==1?'x'+val:val,x+20,129,on&&s[0]?(h==1&&val?coral:pale):0x657489,11);
  if(now)box(x,45,40,2,mint);
 }
 txt(lane==7?'ACCENT':params[lane].toUpperCase(),58,130,mint,11);
 for(k=0;k<7;k++)btn(114+96*k,141,93,22,params[k],lane==k);
 btn(795,34,59,23,'< Rot');btn(858,34,61,23,'Rot >');
 btn(795,61,124,23,'Copy page');btn(795,88,124,23,'Vary');
 btn(795,115,124,23,'Clear page');btn(795,141,124,22,'Accent',lane==7);
 btn(8,141,98,22,flavours[palette]+' +');
 for(j=0;j<16;j++){
  i=page*16+j;s=steps[i];
  if(i>=len||!s[0]||s[2]!=1||s[4]<=100)continue;
  var end=Math.min(i+s[4]/100,len,page*16+16);
  for(k=i+1;k<end;k++)if(steps[k][0]){end=k;break}
  if(end>i+1)box(114+j*42+38,49+(5-s[0])*13,Math.round((end-i-1)*42)+1,10,s[1]>=110?gold:mint);
 }
 if(picker){
  box(0,29,928,139,ink);
  txt('BASSLINES',61,53,gold,11);txt('STABS  /  ARP',61,85,mint,11);txt('ARP',61,117,dim,11);txt('ACID',61,149,coral,11);
  for(j=0;j<order.length;j++){
   var id=order[j],left=114+j%7*115,top=32+Math.floor(j/7)*33;
   box(left,top,110,30,id==patch?mint:id>=21?0x41252b:id>=19?0x153c40:id>=12?0x3b3227:bg);
   txt(presets[id][0],left+55,top+13,id==patch?ink:id>=21?coral:id>=19?mint:id>=12?gold:pale,12);
   txt(id>=21?'ACID  C1':id>=12?(id>=19?'STAB  ':'BASS  ')+pitchName(photos[id-12][1]):id==11?'EMPTY':modes[presets[id][2]].toUpperCase(),left+55,top+25,id==patch?ink:dim,9);
  }
 }
}
function rotate(n){var a=steps.splice(0,len);if(n>0)a.unshift(a.pop());else a.push(a.shift());steps=a.concat(steps)}
function vary(){
 for(var i=0;i<len;i++){
 var s=steps[i];if(!s[0]||i%4==0)continue;
 if(Math.random()<.33)s[0]=s[0]==2?4:2;
 if(Math.random()<.25)s[2]=1+Math.floor(Math.random()*3);
 if(Math.random()<.26)s[3]=1-s[3];
 s[1]=clamp(s[1]+Math.round(30*Math.random()-15),50,127);
 }}
function onclick(x,y,but,cmd,shift){
 drag=null;var d=shift?-1:1,i,j;
 if(picker){
  picker=false;
  if(y>=32&&y<164&&x>=114&&x<919&&(y-32)%33<30)selectPatch(order[Math.floor((x-114)/115)+7*Math.floor((y-32)/33)]);
  g.redraw();return;
 }
 if(y>=30&&y<50&&x<110){audition();return}
 if(y<30){
  if(x<114)return;
  if(x>=832){stop();return}
  if(x>=770){if(undoState){var a=getvalueof();restore(undoState);undoState=a;changed()}return}
  if(x>=138&&x<266){picker=true;g.redraw();return}
  if(x<294){selectPatch(patch+(x<138?-1:d));return}
  edit();
  if(x<384){mode=(mode+5+d)%5;cursor=0;previous=-1}
  else if(x<446){rate=(rate+3+d)%3;clearVoice()}
  else if(x<618){
   var kind=x<528?'len':'swing',val=kind=='len'?len:swing;
   drag=[kind,y,val];if(kind=='len')len=clamp(val+d,1,32);else swing=clamp(val+d,0,40);
  }else if(x<695)transpose=((transpose+2+d+5)%5)-2;
  else{latch=1-latch;if(!latch&&!previewing){notes=down.slice().sort(function(a,b){return a-b});if(!notes.length)clearVoice()}}
 }else if(x<114){
  if(y>=140){edit();flavour((palette+6+d)%6);changed();return}if(y>=50&&y<106){page=y<79?0:1;g.redraw()}return;
 }else if(x>=791){
  if(y>=139){lane=7;g.redraw();return}
  edit();
  if(y<59)rotate(x<856?-1:1);
  else if(y<86){for(i=0;i<16;i++)steps[(1-page)*16+i]=steps[page*16+i].slice();page=1-page;len=32}
  else if(y<113)vary();
  else for(i=page*16;i<page*16+16;i++)steps[i]=[0,96,1,0,60,0,100,0];
 }else if(y>=140){lane=clamp(Math.floor((x-114)/96),0,6);g.redraw();return}
 else{
  j=clamp(Math.floor((x-114)/42),0,15)+16*page;
  edit();var s=steps[j];
  if(y<48){len=j+1}
  else if(y<114){var p=clamp(5-Math.floor((y-48)/13),1,5);s[0]=s[0]==p?0:p;drag=['draw',s[0]];len=Math.max(j+1,len)}
  else{
   if(lane==7){s[1]=s[1]>=110?88:122;changed();return}
   var l=limits[lane],v=s[lane+1];drag=['val',y,v,j];
   if(l[1]==1)s[lane+1]=1-v;
   else if(lane==1)s[2]=1+(v-1+d+4)%4;
   else s[lane+1]=clamp(v+d,l[0],l[1]);
  }
 }
 changed();
}
function ondrag(x,y,but){
 if(!drag)return;
 if(!but){drag=null;return}
 var d=drag,dy=d[1]-y;
 if(d[0]=='draw'){
 if(x<114||x>=786||y<48||y>=113)return;
 var j=page*16+Math.floor((x-114)/42);steps[j][0]=d[1]?5-Math.floor((y-48)/13):0;len=Math.max(len,j+1);
 }else if(Math.abs(dy)>2){
 if(d[0]=='len')len=clamp(d[2]+Math.round(dy/4),1,32);
 if(d[0]=='swing')swing=clamp(d[2]+Math.round(dy/2),0,40);
 if(d[0]=='val'&&limits[lane][1]>1)steps[d[3]][lane+1]=clamp(d[2]+Math.round(dy*(lane==1?.1:lane==3?4:1)),limits[lane][0],limits[lane][1]);
 }
 changed();
}
