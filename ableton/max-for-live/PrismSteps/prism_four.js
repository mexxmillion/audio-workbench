inlets=1; outlets=5;
mgraphics.init();
var g=mgraphics;
g.relative_coords=0; g.autofill=0;
var page=0, tick=-1, solo=-1;
var lane=7, mode=0, head=-1, speed=1, len=16, rows=[], old=null, drag=null;
var hues=[0xc09aff,0x969aff,0x66baff,0x54dbd5,0x80e5aa,0xffd579,0xffa066,0xff797e];
var ink=0x12151e, white=0xf4f6ff, grey=0xabb5cb, mint=0x72e9c7;
function fresh(p){
 var r=[p,0];r.limit=0;r.chance=100;
 for(var j=0;j<64;j++)r.push([0,100,100,72]);
 return r;
}
function span(r){return Math.min(len,r.limit||64);}
function bank(){return 8*Math.floor(lane/8);}
function init(pattern){
 melodic=mono=root=scale=swing=0;oct=1;clearFlags();
 lane=7;page=0;solo=-1;
 rows=[];
 for(var i=0;i<8;i++){
  var a=[ [49,46,45,42,39,38,37,36][i],0 ];
  for(var j=0;j<16;j++){
   var on=pattern && [[0],[6,14],[],[0,2,4,8,10,12,15],[12],[4,12],[11],[0,4,8,12]][i].indexOf(j)>=0;
   a.push([on?1:0,i==3?(j%4?84:57):i==6?58:102,100,72]);
  }
  while(a.length<66)a.push([0,100,100,72]);
  a.limit=0;a.chance=100;rows.push(a);
 }
}
// Melodic rows store scale degrees starting at 36. Drums retain MIDI pitches.
var names='C C# D D# E F F# G G# A A# B'.split(' ');
var scales=[[0,2,3,5,7,8,10],[0,2,4,5,7,9,11],[0,2,3,5,7,9,10],[0,3,5,7,10],[0,2,4,7,9],[0,1,2,3,4,5,6,7,8,9,10,11]];
var scaleNames=['Minor','Major','Dorian','Min pent','Maj pent','Chromatic'];
var melodic=0,mono=0,root=0,scale=0,oct=1,swing=0,locks=[],slides=[],late=[];
var voice=-1,release=null,queued=[],context=this;
function clamp(x,l,h){return Math.max(l,Math.min(h,x));}
function clearFlags(){
 locks=[];slides=[];late=[];
 for(var i=0;i<64;i++){locks.push(0);slides.push(0);late.push(0);}
}
function pitch(r){
 if(!melodic)return r[0];
 var a=scales[scale],d=r[0]-36;
 return (oct+2)*12+root+12*Math.floor(d/a.length)+a[((d%a.length)+a.length)%a.length];
}
function tune(r,p){
 r[0]=clamp(p,0,127);
 while(pitch(r)>127)r[0]--;
 while(pitch(r)<0)r[0]++;
}
function bass(){
 init(false);melodic=mono=1;len=16;speed=1;mode=0;
 for(var i=0;i<8;i++)rows[i][0]=43-i;
 var riff=[[0,0,112,2],[3,0,76,1],[4,4,95,2],[6,5,84,1],[8,0,110,2],[11,2,88,1],[12,3,99,2],[15,6,69,1]];
 for(i=0;i<riff.length;i++){
  var a=riff[i],r=rows[7-a[1]];
  r[2+a[0]]=[1,a[2],100,82];resizeNote(r,a[0],a[3]);
 }
 slides[4]=1;
}
function later(ms,fn){
 var task=new Task(function(){
  var k=queued.indexOf(task);if(k>=0)queued.splice(k,1);
  try{fn();}finally{task.freepeer();}
 },context);
 queued.push(task);task.schedule(ms);return task;
}
function cancelTask(t){
 if(!t)return;
 var k=queued.indexOf(t);
 if(k>=0){queued.splice(k,1);t.cancel();t.freepeer();}
}
function silence(){
 if(voice>=0)outlet(1,[voice,0]);
 voice=-1;release=null;
}
function stop(){
 while(queued.length)cancelTask(queued[0]);
 silence();tick=head=-1;g.redraw();
}
function sound(p,v,ms,delay,single,slide){
 function play(){
  if(!single){outlet(0,[p,v,ms]);return;}
  cancelTask(release);
  var prev=voice;
  if(prev>=0 && (prev==p || !carry))silence();
  outlet(1,[p,v]);
  if(voice>=0)outlet(1,[voice,0]);
  voice=p;carry=slide;
  release=later(ms,silence);
 }
 if(delay>0)later(delay,play);else play();
}
var carry=0;
function offset(step,j){return (step%2?swing:0)+late[j];}
function trigger(r,c,pos,end,unit){
 var delay=unit*offset(tick,pos)/100;
 var slide=mono&&slides[pos],beats=end-pos;
 var gate=slide?1+offset(tick+beats+1,(end+1)%span(r))/100+0.12:c[3]/100;
 var lengthMs=slide?unit*(beats+gate)-delay:Math.min(unit*(beats+gate),unit*(beats+1)-delay);
 var ms=Math.max(1,Math.round(lengthMs));
 sound(pitch(r),c[1],ms,delay,mono,slide);
}
function eraseOthers(r,j){
 if(!mono)return;
 for(var i=0;i<rows.length;i++){
  var other=rows[i];
  if(other!==r && (other[j+2][0]||joined(other,j)))hit(other,j,false);
 }
}
function vary(){
 // Skip entire tie chains, including continuations, and locked columns.
 for(var j=page;j<Math.min(page+16,len);j++){
  if(locks[j])continue;
  var candidates=[],skip=false;
  for(var i=0;i<rows.length;i++){
   var r=rows[i];
   if((r[j+2][0]&2)||(j>0&&(r[j+1][0]&2)))skip=true;
   if(!r[1] && j<span(r) && (solo<0||solo==i))candidates.push(i);
  }
  if(skip||!candidates.length)continue;
  if(mono){
   for(i=0;i<candidates.length;i++)rows[candidates[i]][j+2][0]=0;
   if(Math.random()<0.55){
    var idx=candidates[Math.floor(Math.random()*candidates.length)];
    rows[idx][j+2]=[1,65+Math.floor(Math.random()*49),100,70];
   }
  }else if(candidates.indexOf(lane)>=0){
   rows[lane][j+2]=[Math.random()<0.5?1:0,65+Math.floor(Math.random()*49),100,70];
  }
 }
}
function musicPaint(){
 tile(800,0,154,168,0x192332,1);
 var captions=[['Bass','Drums'],['Key '+names[root],scaleNames[scale]],['Oct '+oct,mono?'Mono':'Poly'],
 ['Swing '+swing+'%','Delay'],['Slide','Lock'],['Vary','Panic'],['< Oct','Oct >']];
 for(var z=0;z<7;z++)for(var f=0;f<2;f++){
  var x=806+f*72,y=4+23*z;
  var active=z==0&&(melodic?f==0:f==1)||z==2&&f&&mono||z==3&&f&&mode==6||z==4&&mode==7+f;
  var disabled=!melodic&&(z==1||z==6||z==2&&!f);
  tile(x,y,69,20,active?mint:0x30394a,1);
  label(captions[z][f],x+34,y+14,disabled?0x81899a:active?ink:z==5&&!f?mint:white,10);
 }
}
function musicClick(x,y){
 var z=Math.floor((y-4)/23),f=x>=878;
 if(z<0||z>6)return;
 if((z==1||z==6||z==2&&!f)&&!melodic)return;
 if(z==3&&f||z==4){
  mode=z==3?6:f?8:7;g.redraw();return;
 }
 if(z==5&&f){stop();outlet(2,'bang');return;}
 var prev=getvalueof();prev.selection=lane;
 if(z==0){
  stop();if(!f)bass();else{init(true);speed=1;len=16;mode=0;}
 }else if(z==1){
  if(f)scale=(scale+1)%scales.length;else root=(root+1)%12;
 }else if(z==2){
  if(f){stop();mono=1-mono;}else oct=oct>=4?-1:oct+1;
 }else if(z==3){drag=['swing',y,swing];drag.before=prev;return;}
 else if(z==5)vary();
 else oct=clamp(oct+(f?1:-1),-1,4);
 for(var i=0;i<rows.length;i++)tune(rows[i],rows[i][0]);
 old=prev;changed();
}


init(true);
// Keep the old eight-row format readable. Each cell fits in 23 bits.
function getvalueof(){
 var a=[-3,speed,len,rows.length,solo,melodic,mono,root,scale,oct,swing];
 for(var n=0;n<64;n++)a.push(locks[n]+2*slides[n]+4*late[n]);
 for(var i=0;i<rows.length;i++){
  var r=rows[i];a.push(r[0],r[1],r.limit,r.chance);
  for(var j=2;j<66;j++){
   var c=r[j];a.push(c[0]+4*c[1]+512*c[2]+65536*c[3]);
  }
 }
 return a;
}
function setvalueof(){restore(arrayfromargs(arguments));}
function restore(a){
 var legacy=a.length==530 && a[0]>=0;
 var modern=a[0]==-3;
 if(!legacy && ((!modern&&a[0]!=-2) || a[3]<1 || a[3]>16 || a.length!=(modern?75:5)+a[3]*68))return;
 if(!modern){melodic=mono=root=scale=swing=0;oct=1;clearFlags();}
 var k=legacy?0:1;
 speed=a[k++];len=a[k++];
 var count=legacy?8:a[k++];
 solo=legacy?-1:a[k++];
 if(modern){
  melodic=a[k++];mono=a[k++];root=a[k++];scale=a[k++];oct=a[k++];swing=a[k++];
  for(var n=0;n<64;n++){var code=a[k++];locks[n]=code&1;slides[n]=(code>>1)&1;late[n]=code>>2;}
 }
 rows=[];
 for(var i=0;i<count;i++){
  var r=fresh(a[k++]);r[1]=a[k++];
  if(!legacy){r.limit=a[k++];r.chance=a[k++];}
  for(var j=2;j<(legacy?18:66);j++){
   if(legacy){r[j]=a.slice(k,k+4);k+=4;}
   else{var v=a[k++];r[j]=[v&3,(v>>2)&127,(v>>9)&127,(v>>16)&127];}
  }
  rows.push(r);
 }
 lane=Math.min(lane,count-1);g.redraw();
}
function addRow(copy){
 if(rows.length>=16)return;
 var r=rows[lane],p=r[0];
 for(var n=0;n<128;n++){
  p=(p+1)%128;
  var used=false;
  for(var i=0;i<rows.length;i++)if(rows[i][0]==p)used=true;
  if(!used)break;
 }
 var b=fresh(p);tune(b,p);
 if(copy){
  b.limit=r.limit;b.chance=r.chance;
  for(var j=2;j<66;j++)b[j]=r[j].slice();
 }
 if(solo>lane)solo++;
 rows.splice(++lane,0,b);
}
// Bit zero stores the original hit. Bit one joins the following cell.
function joined(r,j){return j>0 && j<span(r) && (r[j+1][0]&2);}
function startOf(r,j){while(joined(r,j))j--;return j;}
function join(r,j,on){
 if(j<0||j>=span(r)-1)return;
 if(on){r[startOf(r,j)+2][0]|=1;r[j+2][0]|=2;}
 else {r[j+2][0]&=1;if(r[j+3][0]&2)r[j+3][0]|=1;}
}
function list(t,bpm,run){
 if(!run || t<0){stop();return;}
 var n=Math.round(t/60), div=[4,2,1][speed];
 if(n%div)return;
 tick=n/div;head=tick%len;
 for(var i=0;i<rows.length;i++){
  var r=rows[i],pos=tick%span(r),c=r[pos+2];
  if((solo<0||solo==i) && !r[1] && !joined(r,pos) && (c[0]&1) && Math.random()*10000<c[2]*r.chance){
   var end=pos;
   while(joined(r,end+1))end++;
   trigger(r,c,pos,end,7500*div/Math.max(1,bpm));if(mono)break;
  }
 }
 g.redraw();
}
function color(c,a){g.set_source_rgba((c>>16)/255,((c>>8)&255)/255,(c&255)/255,a);}
function tile(x,y,w,h,c,a){
 color(c,a);g.rectangle_rounded(x,y,w,h,4,4);g.fill();
}
function label(s,x,y,c,z){
 s=String(s);color(c,1);g.set_font_size(z);g.move_to(x-g.text_measure(s)[0]/2,y);g.show_text(s);
}
function note(n){return 'C C# D D# E F F# G G# A A# B'.split(' ')[n%12]+(Math.floor(n/12)-2);}
// Static pad names for the 909-style template. Other kits can map pads differently.
var pads=['Kick','Rim','Snare','Clap','Kick 2','Snare 2','Closed Hat','Snare 3',
          'Low Tom','Mid Tom','Open Hat','High Tom','Crash 2','Crash','Ride','Ride 2'];
function padName(n){return pads[n-36]||'Pad '+n;}
function audition(r){
 // The native makenote path releases previews even when the transport is idle.
 outlet(0,[pitch(r),92,melodic?300:180]);
}
var gridX=170,cellW=29;
function column(x){return Math.floor((x-gridX)/cellW);}
function paint(){
 if(browserOpen){drawBrowser();return;}
 tile(0,0,954,168,ink,1);g.select_font_face('Arial',0,1);musicPaint();
 tile(6,4,63,19,mode==5?mint:0x2b3141,1);label('Length',37,17,mode==5?ink:white,10);
 var buttons=['Steps','Velocity','Chance','Gate','Tie',['1/8','1/16','1/32'][speed],len+' steps','Presets','Clear','Undo'];
 for(var i=0;i<10;i++){
  var x=74+i*56;
  tile(x,4,53,19,i==7?0x24625c:i==mode&&i<5?mint:0x2b3141,1);
  label(buttons[i],x+26,17,i==mode&&i<5?ink:i==9&&!old?0x757e91:white,10);
 }
 var sel=rows[lane], accent=hues[lane%8];
 tile(638,0,162,168,0x1c2230,1);
 var lines=[['<', 'Rows '+(bank()+1)+'-'+Math.min(bank()+8,rows.length),'>'],
 ['+ Row','Copy','Remove'],['<', 'Steps '+(page+1)+'-'+(page+16),'>'],
 ['Pattern  '+len,'Row  '+(sel.limit||'All')],['-','Loop '+span(sel),'+'],
 ['Odds '+sel.chance+'%',solo==lane?'Solo on':'Solo'],['Clear row','Follow']];
 for(var z=0;z<7;z++){
  var fields=lines[z],w2=150/fields.length;
  for(var f=0;f<fields.length;f++){
   var xx=645+f*w2,yy=4+z*23;
   if(fields.length==3 && z!=1){xx=645+[0,28,122][f];w2=f==1?94:28;}
   var active=(z==5&&f==1&&solo==lane)||(z==3&&f==1&&sel.limit);
   var disabled=z==1&&(f==2?rows.length==1:rows.length==16);
   tile(xx,yy,w2-3,20,active?accent:0x30394a,1);
   label(fields[f],xx+(w2-3)/2,yy+14,disabled?0x747d91:active?ink:z==4?accent:white,10);
  }
 }
 label('M',16,36,grey,9);label(melodic?'SCALE':'DRUM',62,36,grey,9);label('PITCH',130,36,grey,9);
 for(var j=0;j<16;j++){
  x=gridX+cellW*j;
  if(locks[j+page])tile(x,24,26,2,0xffd579,1);
  if(slides[j+page])tile(x,37,26,2,mint,1);
  if(j+page==head)tile(x,25,26,13,white,1);
  label(j+page+1,x+13,35,j+page==head?ink:j+page>=len?0x545c70:j%4?grey:white,10);
 }
 for(i=bank();i<Math.min(bank()+8,rows.length);i++){
  var y=40+(i%8)*16,r=rows[i],h=hues[i%8];
  tile(7,y,18,14,r[1]?0xff7777:0x303645,1);
  label('M',16,y+11,r[1]?ink:grey,9);
  if(lane==i)tile(25,y,3,14,h,1);
  var midi=pitch(r),black=note(midi).indexOf('#')>=0;
  tile(28,y,66,14,h,i==lane?0.42:0.16);
  label(melodic?('MIDI '+midi):padName(midi),61,y+11,i==lane?white:h,10);
  tile(96,y,16,14,0x363e50,1);label('-',104,y+11,white,12);
  tile(114,y,34,14,melodic?(black?0x394259:white):h,melodic?1:0.18);
  label(note(midi),131,y+11,melodic?(black?white:ink):h,10);
  tile(150,y,16,14,0x363e50,1);label('+',158,y+11,white,12);
  if(mode==1 && i!=lane)continue;
  for(j=page;j<page+16;j++){
   var linked=joined(r,j), c=r[startOf(r,j)+2], dim=r[1]||j>=span(r)||(solo>=0&&solo!=i);
   var w=j%4==3?24:27, bg=j==tick%span(r)?0x626c82:j>=span(r)?0x191d26:Math.floor(j/4)%2?0x303749:0x242a38;
   x=gridX+cellW*(j-page);
   if(mode>=6){
    var mark=mode==6?late[j]:mode==7?slides[j]:locks[j];
    tile(x,y,w,14,mark?(mode==8?0xffd579:mint):bg,mark?0.33:1);
    if(c[0]&1)tile(x,y,w,14,h,dim?0.2:1);
    if(mark||mode==6)label(mode==6?'+'+mark:mode==7?'>>':'L',x+13,y+11,(c[0]&1)&&!dim?ink:white,10);
    continue;
   }
   if(mode==1){
    tile(x,40,w,125,bg,1);
    for(var q=1;q<4;q++)tile(x,55+27*q,w,1,white,0.12);
    if(c[0]&1){
     var height=Math.max(2,108*c[1]/127);
     tile(x,165-height,w,height,h,dim?0.22:linked?0.42:0.94);
     if(linked)tile(x-6,165-height,10,2,h,1);
     label(c[1],x+13,52,dim?grey:white,11);
    }
    continue;
   }
   tile(x,y,w,14,bg,1);
   if(c[0]&1){
    tile(x,y,w,14,h,dim?0.23:linked?0.52:mode?1:0.4+c[1]*0.0047);
    if(linked)tile(x-8,y+5,24,4,h,1);
    else if(mode==5)label(duration(r,j),x+13,y+11,dim?grey:ink,10);
    else if(mode==2||mode==3)label(c[mode],x+13,y+11,dim?grey:ink,10);
    else tile(x+3,y+10,Math.max(2,18*c[1]/127),2,ink,0.46);
   }
   if(j==span(r)-1 && r.limit)tile(x+w-2,y,2,14,h,1);
   if(mode==4 && j<span(r)-1)tile(x+w-3,y+3,4,8,joined(r,j+1)?white:grey,0.9);
  }
 }
}
function changed(){notifyclients();g.redraw();}
function velocity(j,y){
 eraseOthers(rows[lane],j);
 var c=rows[lane][startOf(rows[lane],j)+2];
 c[0]|=1;c[1]=Math.min(127,Math.max(1,Math.round((165-y)*127/108)));
}
function hit(r,j,on){
 if(!on){
  if(j>0)r[j+1][0]&=1;
  if(j<63 && (r[j+2][0]&2) && (r[j+3][0]&2))r[j+3][0]|=1;
  r[j+2][0]=0;
 }else {eraseOthers(r,j);r[j+2][0]|=1;}
}
function panel(x,y){
 var z=Math.floor((y-4)/23), f=Math.floor((x-645)/50),right=x>=720;
 if(x<645||x>=795||z<0||z>6)return;
 var r=rows[lane],dir=x<673?-1:x>=767?1:0;
 if(z==0){
  if(dir<0)lane=0;
  if(dir>0&&rows.length>8)lane=8;
  g.redraw();return;
 }
 if(z==2){
  page=Math.max(0,Math.min(48,page+dir*16));g.redraw();return;
 }
 var snapshot=getvalueof();snapshot.selection=lane;
 if(z==1){
  if(f<2)addRow(f==1);
  else if(rows.length>1){
   if(solo==lane)solo=-1;else if(solo>lane)solo--;
   rows.splice(lane,1);lane=Math.min(lane,rows.length-1);
  }
 }else if(z==3 || z==4){
  if(z==4 && dir){
   r.limit=Math.min(64,Math.max(1,span(r)+dir));len=Math.max(len,r.limit);
  }else drag=[z==3&&!right?'pattern':'limit',y,z==3&&!right?len:span(r),len];
 }else if(z==5){
  if(right)solo=solo==lane?-1:lane;
  else drag=['odds',y,r.chance];
 }else if(z==6){
  if(right)r.limit=0;
  else for(var q=2;q<66;q++)r[q][0]=0;
 }
 if(!drag)old=snapshot;else drag.before=snapshot;
 changed();
}
function duration(r,j){
 var n=1;while(joined(r,j+n))n++;return n;
}
function resizeNote(r,j,n){
 var end=j+duration(r,j);
 for(var q=j;q<end;q++)r[q+2][0]&=1;
 for(q=j;q<j+n-1;q++)r[q+2][0]|=2;
 if(joined(r,j+n))join(r,j+n-1,false);
}
function onclick(x,y,but,cmd){
 drag=null;
 if(browserOpen){browseClick(x,y);return;}
 if(y<25&&x>=466&&x<522){browserOpen=true;bassTab=extended&&melodic;notice='';g.redraw();return;}
 if(x>=800){musicClick(x,y);return;}
 if(x>=638){panel(x,y);return;}
 var i=bank()+Math.floor((y-40)/16),j=page+column(x),k=Math.floor((x-74)/56);
 if(y<25 && x<74){mode=5;g.redraw();return;}
 if(y<25 && k>=0 && k<5){mode=k;g.redraw();return;}
 var before=getvalueof();before.selection=lane;
 if(y<25){
  if(k==5)speed=(speed+1)%3;
  else if(k==6)len=len==8?12:len==12?16:len==16?32:len==32?48:len==48?64:8;
  else if(k==7){stop();if(melodic)bass();else{init(true);speed=1;len=16;}}
  else if(k==8){stop();clearFlags();for(var z=0;z<rows.length;z++)for(var q=2;q<66;q++)rows[z][q][0]=0;}
  else if(k==9 && old){stop();restore(old);if(old.selection!=null)lane=old.selection;}
  else return;
 }else if(y<40 && x>=gridX && j<page+16)len=j+1;
 else if(y>=40 && (i<rows.length || (mode==1 && x>=gridX))){
  if(mode!=1||x<gridX)lane=i;
  var r=rows[lane];
  if(x<27)r[1]=1-r[1];
  else if(x<gridX){
   if((x>=95 && x<113)||x>=149){
    tune(r,r[0]+(x<113?-1:1));audition(r);
   }else{
    audition(r);drag=[r,0,r[0],y];drag.select=before;g.redraw();return;
   }
  }else if(j<page+16){
   var c=r[startOf(r,j)+2];
   if(mode==6)drag=['delay',y,late[j],j];
   else if(mode==7||mode==8){
    var values=mode==7?slides:locks;
    if(mode==7&&!mono){stop();mono=1;}
    values[j]=1-values[j];drag=['flag',values,j,values[j]];
   }
   else if(mode==1){velocity(j,y);drag=['vel',j,y];}
   else if(mode==5){
    var start=startOf(r,j);
    c[0]|=1;drag=['size',start,y,duration(r,start),getvalueof()];
   }
   else if(mode==4 || (mode==0&&cmd)){
    var edge=j-((x-gridX)%cellW<cellW/2?1:0);
    var on=!joined(r,edge+1);
    if(mode==4)join(r,edge,on);
    drag=['tie',j,mode==4?on:true,before];
   }else if(mode){c[0]|=1;drag=[c,mode,c[mode],y];}
   else{var val=!(c[0]&1);hit(r,j,val);drag=[null,val,i,j];}
  }else return;
 }else return;
 old=before;changed();
}
function ondrag(x,y,but){
 if(!drag)return;
 var d=drag,j=page+Math.max(0,Math.min(15,column(x))),k;
 if(d.select){
  var was=d[0][0];
  tune(d[0],d[2]+Math.round((d[3]-y)/4));
  if(was!=d[0][0]){old=d.select;audition(d[0]);changed();}
  if(!but)drag=null;
  return;
 }
 if(d[0]=='flag'){
  for(k=Math.min(d[2],j);k<=Math.max(d[2],j);k++)d[1][k]=d[3];
  d[2]=j;
 }else if(d[0]=='delay')late[d[3]]=clamp(d[2]+Math.round((d[1]-y)/2),0,35);
 else if(d.before){
  if(y==d[1]&&!d.moved){if(!but)drag=null;return;}
  d.moved=true;old=d.before;
  var v=d[2]+Math.round((d[1]-y)/(d[0]=='odds'?1:2));
  if(d[0]=='swing')swing=clamp(d[2]+Math.round((d[1]-y)/2),0,40);
  else if(d[0]=='odds')rows[lane].chance=Math.min(100,Math.max(0,v));
  else if(d[0]=='pattern')len=Math.min(64,Math.max(1,v));
  else{rows[lane].limit=Math.min(64,Math.max(1,v));len=Math.max(d[3],rows[lane].limit);}
 }else if(d[0]=='size'){
  restore(d[4]);
  var r=rows[lane],n=Math.max(1,Math.min(span(r)-d[1],d[3]+Math.round((d[2]-y)/4)));
  if(d[1]<span(r))resizeNote(r,d[1],n);
 }else if(d[0]=='vel'){
  for(k=Math.min(j,d[1]);k<=Math.max(j,d[1]);k++)
   velocity(k,j==d[1]?y:d[2]+(y-d[2])*(k-d[1])/(j-d[1]));
  d[1]=j;d[2]=y;
 }else if(d[0]=='tie'){
  if(j!=d[1]||d[4]){
   d[4]=true;restore(d[3]);
   for(k=Math.min(j,d[1]);k<Math.max(j,d[1]);k++)join(rows[lane],k,true);
  }
 }
 else if(d[0])d[0][d[1]]=Math.max(d[1]==0||d[1]==2?0:1,Math.min(d[1]<2?127:100,d[2]+Math.round((d[3]-y)/(d[1]?1:4))));
 else{
  for(k=Math.min(j,d[3]);k<=Math.max(j,d[3]);k++)hit(rows[d[2]],k,d[1]);
  d[3]=j;
 }
 if(!but)drag=null;
 changed();
}

var extended=true;
// Shared preset browser for Prism Steps and Prism Steps 4.
// Each hex digit marks a zero-based sixteenth. A slash separates bars.
// Header: name, tempo hint, swing. Rows: kick, snare, closed, open, clap, rim, tom, crash.
var grooves=[
 ['House',124,8,'048c','4c','13579bdf','26ae','4c','7/f','/d','0'],
 ['Deep House',120,19,'048c/048bc','4c','03578bdf','26ae','c','39/39f','/d',''],
 ['Tech House',127,12,'048c','4c','03578bdf','26ae','4c','1ab/1a','7/7f','0'],
 ['Trance',138,0,'048c','4c','01345789bcdf','26ae','4c','7f','/def','0'],
 ['Progressive',128,4,'048c','4c','13579bdf','26ae','c','3b/37b','a/af','0'],
 ['Techno',134,2,'048c','/4c','02468ace','7f','4c','39b','25ad/25a','0'],
 ['UK Garage',132,26,'07a/069f','4c','02367abef','5d','4c','39/3b','/a',''],
 ['Dubstep',140,5,'036b/026af','8','024679ce','5d','8','7/f','/de','0'],
 ['Drum & Bass',174,0,'0a/03a','4c','024689ae','7f','c','36b/36bd','/e','0'],
 ['Breakbeat',134,10,'036a/038b','4c','02368abef','5d','4','79/79b','/ef','0'],
 ['Hip Hop',90,24,'037a/0279b','4c','024678ace','b/f','c','3d/37d','',''],
 ['Trap',144,9,'03a/06be','8','024567ace/01246789acdef','b','8','f/3','/d','0'],
 ['Rock',120,0,'028a/028ab','4c','02468ace','/f','','','/def','0'],
 ['Indie',113,5,'038b/0368b','4c','02468ac','e','/c','7/7d','/f','0'],
 ['Funk',105,14,'036ab/039a','4c','01235689abcd','7e','c','3b/39f','/d',''],
 ['Disco',118,7,'048c','4c','01345789bcdf','26ae','4c','39/39b','/f','0'],
 ['Reggaeton',96,0,'048c','36be','02468ace','/f','3b','6e','/a',''],
 ['Starter Beat',120,0,'048c','4c','0248acf','6e','c','b','','0']
];
var lowLines=[
 ['House bass',124,9,'..0...4...0...6.','..0...4...03..4.'],
 ['Trance roll',138,0,'.070.070.047.070','.070.070.470.640'],
 ['Deep pulse',120,16,'..0..04...0..6..','..0..04...3..40.'],
 ['Garage sub',132,24,'0..4..0...6..0..','0..4...0.3...64.'],
 ['Half time',140,0,'0.....0...4..6..','0..7..0....3..4.'],
 ['Starter Riff',120,0,'','']
];
var browserOpen=false,bassTab=false,loadedName='Current pattern',lastPattern='',notice='',saveSnapshot=null;
function presetSoundOff(){
 if(extended){stop();outlet(2,'bang');}
 else outlet(1,'bang');
}
function presetStart(){
 old=getvalueof();old.selection=lane;drag=null;
 presetSoundOff();mode=0;page=0;lane=7;
}
function presetDone(name){
 loadedName=name;lastPattern=getvalueof().join(',');notice='';changed();
}
function chooseGroove(i){
 var p=(bassTab?lowLines:grooves)[i];if(!p)return;
 presetStart();init(false);speed=1;len=32;
 if(bassTab){
  if(i==5)bass();
  else{
   melodic=mono=1;swing=p[2];
   for(var a=0;a<8;a++)rows[a][0]=43-a;
   var seq=p[3]+p[4];
   for(var j=0;j<32;j++){
    var ch=seq.charAt(j);if(!ch||ch=='.')continue;
    var r=rows[7-Number(ch)];
    r[2+j]=[1,j%4==2?115:j%2?83:101,100,i==1?55:84];
    if(i!=1&&seq.charAt(j+1)=='.')resizeNote(r,j,2);
    if(i==3&&(j==13||j==29)&&seq.charAt(j+1)!='.')slides[j]=1;
   }
  }
 }else if(i==17){init(true);len=16;}
 else{
  if(extended)swing=p[2];
  var lanes=[7,5,3,1,4,6,2,0];
  for(var k=0;k<8;k++){
   var bars=p[k+3].split('/');
   for(var b=0;b<2;b++){
    var hits=bars[b%bars.length];
    for(var n=0;n<hits.length;n++){
     var pos=parseInt(hits.charAt(n),16);
     var velocity=[pos%4?98:118,115,pos%2?62:pos%4?88:75,95,88,57,81,96][k];
     rows[lanes[k]][2+16*b+pos]=[1,velocity+((pos*3+b*5+k)%9)-4,100,k==3?92:65];
    }
   }
  }
 }
 presetDone(p[0]);
}
function presetButton(x,w,title,on){
 tile(x,5,w,23,on?mint:0x313d50,1);label(title,x+w/2,20,on?ink:white,11);
}
function drawBrowser(){
 var w=extended?954:800,cell=(w-16)/6;
 tile(0,0,w,168,ink,1);g.select_font_face('Arial',0,1);
 presetButton(8,67,'Drums',!bassTab);
 if(extended)presetButton(80,62,'Bass',bassTab);
 var title=notice||loadedName+(lastPattern&&lastPattern!=getvalueof().join(',')?'  *':'');
 label(title.substr(0,40),Math.floor((w-226+(extended?148:82))/2),20,0xffd579,12);
 presetButton(w-225,75,'Save As...',false);presetButton(w-145,65,'Load...',false);presetButton(w-75,67,'Done',true);
 var bankList=bassTab?lowLines:grooves;
 for(var i=0;i<bankList.length;i++){
  var p=bankList[i],x=8+i%6*cell,y=34+Math.floor(i/6)*44,h=hues[(Math.floor(i/6)*2+1)%8];
  var sel=loadedName==p[0];
  tile(x,y,cell-5,40,sel?0x344956:0x242d40,1);
  tile(x,y+5,3,30,sel?mint:h,1);
  label(p[0],x+(cell-5)/2,y+15,sel?mint:white,12);
  label(p[1]+' bpm',x+28,y+31,grey,10);
  var step=(cell-66)/16;
  for(var j=0;j<16;j++){
   var active=bassTab?(i==5?'0368bcf'.indexOf(j.toString(16))>=0:p[3].charAt(j)!='.'):p[3].split('/')[0].indexOf(j.toString(16))>=0;
   tile(x+56+j*step,y+(active?23:27),step-1,active?9:4,active?h:0x4a5871,1);
  }
 }
 if(bassTab){
  label('Use a bass instrument on this track. The pattern plays in C minor.',w/2,105,white,13);
  label('Done returns to the editor. Change key, scale or octave there.',w/2,128,grey,12);
 }
}
function browseClick(x,y){
 var w=extended?954:800;
 if(y<32){
  if(x<76||extended&&x<143){bassTab=x>=76;notice='';}
  else if(x>=w-77)browserOpen=false;
  else if(x>=w-147){notice='Select a pattern file';outlet(extended?4:3,'bang');}
  else if(x>=w-227){saveSnapshot=getvalueof();notice='Choose a file name';outlet(extended?3:2,'bang');}
 }else if(x>=8&&x<w-8&&y>=34&&y<166){
  var c=(w-16)/6;if((x-8)%c<c-5&&(y-34)%44<40)chooseGroove(Math.floor((x-8)/c)+6*Math.floor((y-34)/44));
 }
 g.redraw();
}
function fileName(path){return String(path).split(/[\\/:]/).pop().replace(/\.(json|txt)$/i,'')}
function cancelpreset(){notice='';saveSnapshot=null;g.redraw()}
function writepreset(){
 var path=arrayfromargs(arguments).join(' '),f;
 if(!saveSnapshot)return;
 try{
  var text=JSON.stringify({format:'PrismSteps',version:1,pattern:saveSnapshot});
  f=new File(path,'write','TEXT');if(!f.isopen)throw Error();
  f.position=0;f.writestring(text);if(f.position!=text.length)throw Error();
  f.eof=f.position;f.close();
  lastPattern=saveSnapshot.join(',');loadedName=fileName(path);notice='Saved   '+loadedName;
 }catch(e){if(f&&f.isopen)f.close();notice='Save failed. Try another folder.'}
 saveSnapshot=null;g.redraw();
}
function validPattern(a){
 if(!(a instanceof Array)||a.length<73||a.length>1163)return false;
 for(var j=0;j<a.length;j++)if(typeof a[j]!='number'||!isFinite(a[j])||a[j]!=Math.floor(a[j]))return false;
 var m=a[0]==-3,k=m?75:5;
 if(!m&&a[0]!=-2||a[1]<0||a[1]>2||a[2]<1||a[2]>64||a[3]<1||a[3]>16||a[4]<-1||a[4]>=a[3]||a.length!=k+68*a[3])return false;
 if(m){
  var lo=[0,0,0,0,-1,0],hi=[1,1,11,5,4,40];
  for(j=0;j<6;j++)if(a[5+j]<lo[j]||a[5+j]>hi[j])return false;
  for(j=11;j<75;j++)if(a[j]<0||a[j]>143)return false;
 }
 for(var i=0;i<a[3];i++){
  if(a[k]<0||a[k]>127||a[k+1]<0||a[k+1]>1||a[k+2]<0||a[k+2]>64||a[k+3]<0||a[k+3]>100)return false;
  k+=4;
  for(j=0;j<64;j++){
   var z=a[k++];if(z<0||z>0x7fffff||((z>>9)&127)>100||(z>>16)>100)return false;
  }
 }
 return true;
}
function readpreset(){
 var path=arrayfromargs(arguments).join(' '),f;
 try{
  f=new File(path,'read');if(!f.isopen||f.eof>32000||!f.eof)throw Error();
  var data=JSON.parse(f.readstring(f.eof));f.close();
  var a=data.pattern;
  if(data.format!='PrismSteps'||data.version!==1||!validPattern(a))throw Error();
  if(!extended&&a[0]==-3){notice='Open this file in Prism Steps 4';g.redraw();return}
  presetStart();restore(a);presetDone(fileName(path));notice='Loaded   '+loadedName;
 }catch(e){if(f&&f.isopen)f.close();notice='Invalid file. Pattern unchanged.'}
 g.redraw();
}
