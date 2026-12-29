// Volt Arp • Max for Live. All UI coordinates are in device pixels.
inlets=1;outlets=1;
var g=mgraphics;g.init();g.relative_coords=0;g.autofill=0;
var ctx=this,notes=[],down=[],velocity={},pending=[],offTask=null,voice=-1,carry=false;
var head=-1,lastTick=-1,cursor=0,previous=-1,drag=null,undoState=null,page=0,lane=1;
var mode=0,rate=1,len=16,swing=10,latch=0,patch=0,steps=[],dirty=0,transpose=0;
var modes=['Bass','Up','Down','Bounce','Scatter'],rates=['1/8','1/16','1/32'];
var params=['Velocity','Repeat','Slide','Gate','Same','Chance','Late'];
var limits=[[1,127],[1,4],[0,1],[8,100],[0,1],[0,100],[0,35]];
var palette=0,flavours=['FIFTH','MINOR','DARK','ACID','MAJOR'],jumps=[[7,19],[3,15],[5,10],[1,13],[4,16]];
function flavour(n){
 palette=n;offsets[3]=jumps[n][0];offsets[5]=jumps[n][1];rows[2]='+'+offsets[3];rows[0]='+'+offsets[5];
}
var offsets=[0,-12,0,7,12,19],rows=['+19','+12','+7','ROOT','-12'];
// pitch cells, order, swing, repeated hits, slides, reuse base, velocity accents
var presets=[
 ['Relay 01','0204202030242024',0,12,[6,12],[3,10],[4,11],[1,4,8,14]],
 ['Acid Teeth','2203204022034202',0,17,[1,6,13],[0,3,8,11,15],[1,4,9],[0,4,8,11,15]],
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
function clamp(n,l,h){return Math.max(l,Math.min(h,n))}
function has(a,i){return a.indexOf(i)>=0}
function loadPatch(k){
 patch=(k+presets.length)%presets.length;flavour([0,3,0,0,2,4,1,0,2,1,3,0][patch]);var p=presets[patch];steps=[];mode=p[2];rate=1;len=p[1].length;swing=p[3];page=dirty=0;transpose=0;
 for(var i=0;i<32;i++)steps.push([Number(p[1].charAt(i))||0,has(p[7],i)?124:86+(i*7)%16,has(p[4],i)?2:1,+has(p[5],i),i%3?56:74,+has(p[6],i),100,0]);
 if(patch==1){steps[13][2]=3;steps[4][7]=8}
 if(patch==8){steps[15][6]=55;steps[6][7]=14}
 if(patch==9)steps[30][2]=3;
}
loadPatch(0);
function getvalueof(){
 var a=[11,patch,mode,rate,len,swing,latch,transpose,dirty];
 for(var i=0;i<32;i++)a=a.concat(steps[i]);a.push(palette);return a;
}
function restore(a){
 if(a.length!=266||a[0]!=11)return;
 clearVoice();flavour(a[265]);patch=a[1];mode=a[2];rate=a[3];len=a[4];swing=a[5];latch=a[6];transpose=a[7];dirty=a[8];page=0;
 for(var i=0;i<32;i++)steps[i]=a.slice(9+i*8,17+i*8);
 if(!latch)notes=down.slice().sort(function(a,b){return a-b});g.redraw();
}
function setvalueof(){restore(arrayfromargs(arguments))}
function edit(){undoState=getvalueof();dirty=1}
function changed(){notifyclients();g.redraw()}
function later(ms,fn){
 var t=new Task(function(){var k=pending.indexOf(t);if(k>=0)pending.splice(k,1);try{fn()}finally{t.freepeer()}},ctx);
 pending.push(t);t.schedule(Math.max(1,ms));return t;
}
function cancel(t){var i=pending.indexOf(t);if(i>=0){pending.splice(i,1);t.cancel();t.freepeer()}}
function silence(){if(voice>=0)outlet(0,[voice,0]);voice=-1;offTask=null;carry=false}
function clearVoice(){while(pending.length)cancel(pending[0]);silence();cursor=0;previous=-1;head=lastTick=-1}
function stop(){clearVoice();notes=[];down=[];velocity={};g.redraw()}
function notifydeleted(){stop()}
function control(cc,v){if(cc==120||cc==123)stop()}
function key(p,v){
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
 cancel(offTask);
 if(voice>=0&&(!carry||voice==p))silence();
 outlet(0,[p,v]);
 if(voice>=0)outlet(0,[voice,0]);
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
 for(var j=0;j<s[2];j++){
  var leg=s[3]&&j==s[2]-1&&steps[(head+1)%len][0];
  hit(pitch,Math.max(1,vel-j*10),unit*start+j*width,leg?width+12:Math.max(2,Math.min(width-2,width*s[4]/100)),leg);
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
 btn(114,5,22,22,'<');txt(presets[patch][0]+(dirty?' *':''),202,20,gold,12);btn(267,5,22,22,'>');
 btn(298,5,84,22,modes[mode]+' +');btn(386,5,58,22,rates[rate]);btn(448,5,78,22,'Loop '+len);btn(530,5,86,22,'Swing '+swing);
 btn(620,5,73,22,'Oct '+(transpose>0?'+':'')+transpose);btn(697,5,69,22,'Latch',latch);
 btn(770,5,58,22,'Undo');btn(832,5,87,22,'PANIC');
 txt(notes.length?pitchName(notes[0])+'  x'+notes.length:'HOLD KEY',45,44,notes.length?mint:dim,11);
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
   for(k=0;k<s[2];k++)box(x+1+k*39/s[2],y+1,Math.max(3,Math.round(37*s[4]/100/s[2])),10,c);
   if(s[3])box(x+28,y+5,15,3,coral);
   if(s[5])box(x+34,y+1,4,3,pale);
  }
  var val=s[lane+1],h=limits[lane][1];
  box(x,116,40,20,bg);box(x,134,Math.round(40*val/h),2,on&&s[0]?mint:0x465463);
  txt(h==1?(val?'ON':'-'):lane==1?'x'+val:val,x+20,129,on&&s[0]?(h==1&&val?coral:pale):0x657489,11);
  if(now)box(x,45,40,2,mint);
 }
 txt(params[lane].toUpperCase(),58,130,mint,11);
 for(k=0;k<7;k++)btn(114+96*k,141,93,22,params[k],lane==k);
 btn(795,34,59,23,'< Rot');btn(858,34,61,23,'Rot >');
 btn(795,61,124,23,'Copy page');btn(795,88,124,23,'Vary');
 btn(795,115,124,23,'Clear page');txt('SHIFT + CLICK',857,151,dim,10);txt('to go back',857,162,dim,9);
 btn(8,141,98,22,flavours[palette]+' +');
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
 if(y<30){
  if(x<114)return;
  if(x>=832){stop();return}
  if(x>=770){if(undoState){var a=getvalueof();restore(undoState);undoState=a;changed()}return}
  edit();
  if(x<294){clearVoice();loadPatch(patch+(x<138?-1:d))}
  else if(x<384){mode=(mode+5+d)%5;cursor=0;previous=-1}
  else if(x<446){rate=(rate+3+d)%3;clearVoice()}
  else if(x<618){
   var kind=x<528?'len':'swing',val=kind=='len'?len:swing;
   drag=[kind,y,val];if(kind=='len')len=clamp(val+d,1,32);else swing=clamp(val+d,0,40);
  }else if(x<695)transpose=((transpose+2+d+5)%5)-2;
  else{latch=1-latch;if(!latch){notes=down.slice().sort(function(a,b){return a-b});if(!notes.length)clearVoice()}}
 }else if(x<114){
  if(y>=140){edit();flavour((palette+5+d)%5);changed();return}if(y>=50&&y<106){page=y<79?0:1;g.redraw()}return;
 }else if(x>=791){
  if(y>=139)return;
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
 if(d[0]=='val'&&limits[lane][1]>1)steps[d[3]][lane+1]=clamp(d[2]+Math.round(dy/(lane==1?10:1)),limits[lane][0],limits[lane][1]);
 }
 changed();
}
