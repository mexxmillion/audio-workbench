// Prism Voices • MIDI Generator for Live 12
inlets=2;outlets=2;
var g=mgraphics;g.init();g.relative_coords=0;g.autofill=0;
var keys='C C# D Eb E F F# G Ab A Bb B'.split(' ');
var quality=['maj','min','dim','aug','sus2','sus4','6','m6','maj7','m7','7','m7b5','dim7','mMaj7','add9','madd9','6/9','m6/9','maj9','m9','9','7sus4','11','m11','maj13','m13','13','7b9','7#9','7b13','maj7#11','9#11'];
// Order sets priorities when thinning a chord. Sort only after choosing tones.
var tones=[
 [0,4,7],[0,3,7],[0,3,6],[0,4,8],[0,2,7],[0,5,7],[0,4,9,7],[0,3,9,7],
 [0,4,11,7],[0,3,10,7],[0,4,10,7],[0,3,6,10],[0,3,6,9],[0,3,11,7],
 [0,4,14,7],[0,3,14,7],[0,4,9,14,7],[0,3,9,14,7],[0,4,11,14,7],[0,3,10,14,7],
 [0,4,10,14,7],[0,5,10,7],[0,10,17,14,7,4],[0,3,10,17,14,7],
 [0,4,11,21,14,7],[0,3,10,21,14,7],[0,4,10,21,14,7],[0,4,10,13,7],[0,4,10,15,7],[0,4,10,20,7],[0,4,11,18,7],[0,4,10,18,14,7]
];
var styles=['Close','Open','Drop 2','Two hands','Wide piano','Guitar'];
var durations=[.25,.5,1,1.5,2,3,4,6,8],times=['1/16','1/8','1/4','3/8','1/2','3/4','1 bar','1.5 bar','2 bars'];
var strokes=['Block','Up','Down','Roll'],bank=[
 ['First light',[[0,0],[2,1],[0,0],[2,1]],0,3],
 ['Velvet keys',[[0,18],[9,19],[2,23],[7,26]],3,7],
 ['Dusk house',[[9,19],[5,18],[0,14],[7,21]],1,5],
 ['After hours',[[2,19],[7,27],[0,18],[9,28]],4,7],
 ['Slow glass',[[5,30],[4,9],[9,23],[7,31]],2,5],
 ['Wood strings',[[4,1],[0,14],[7,0],[2,5]],5,6],
 ['Midnight',[[0,19],[8,8],[3,16],[10,21]],3,6],
 ['Blue room',[[2,23],[7,26],[0,18],[0,16]],3,8],
 ['Open sky',[[0,4],[7,5],[9,15],[5,14]],1,5],
 ['Minor turn',[[2,11],[7,27],[0,13],[0,17]],2,4],
 ['Trance lift',[[9,1],[5,0],[0,0],[7,0]],4,6],
 ['One chord',[[0,0]],0,3]
];
var chords=[],selected=0,which=0,all=false,menu='',shiftKey=0,oct=0,offset=0,undoData=null,contextData={},cache={},lastOut=null;
function clip(x,l,h){return Math.min(h,Math.max(l,x))}
function mod(x,n){return (x%n+n)%n}
function num(a,b){return a-b}
function init(n){
 var p=bank[n];which=n;chords=[];shiftKey=oct=offset=selected=0;
 for(var i=0;i<p[1].length;i++)chords.push([p[1][i][0],p[1][i][1],p[2],p[3],0,6,p[2]==5?2:0,0]);
 all=false;
}
init(0);
function getvalueof(){var a=[1,which,selected,+all,shiftKey,oct,offset];for(var i=0;i<chords.length;i++)a=a.concat(chords[i]);return a}
function restore(a){
 if(a[0]!=1||a.length<15||a.length>71||(a.length-7)%8)return;
 var list=[];for(var i=7;i<a.length;i+=8)list.push(a.slice(i,i+8));
 chords=list;which=a[1];selected=clip(a[2],0,list.length-1);all=!!a[3];shiftKey=a[4];oct=a[5];offset=a[6];menu='';g.redraw();
}
function setvalueof(){restore(arrayfromargs(arguments))}
function remember(){undoData=getvalueof()}
function update(){menu='';notifyclients();g.redraw();outlet(1,'bang')}
function edit(index,value){
 remember();
 for(var i=0;i<chords.length;i++)if(i==selected||all&&index>=2){
  var c=chords[i];c[index]=value;
  if(index==1)c[3]=Math.max(c[3],tones[value].length);
  if(c[2]==5)c[3]=Math.min(6,c[3]);
  c[4]=Math.min(c[4],Math.min(c[3],tones[c[1]].length)-1);
 }
 update();
}
function invert(a,k){while(k-->0){var b=a.shift();while(b<=a[a.length-1])b+=12;a.push(b)}return a}
function contains(a,n){return a.indexOf(n)>=0}
// Search standard tuning for a compact fingering with the requested bass.
function guitar(root,pitches,n,lowest){
 var tuning=[40,45,50,55,59,64],best=[],score=-1e9,key=[root,pitches.join('.'),n,lowest].join('/');
 if(cache[key])return cache[key].slice();
 var wanted=[];for(var j=0;j<pitches.length;j++)wanted.push(mod(pitches[j],12));
 for(var start=1;start<=12;start++){
  var options=[];
  for(var i=0;i<6;i++){
   var opts=[];for(var f=0;f<=start+3;f++)if((!f||f>=start)&&contains(wanted,(tuning[i]+f)%12))opts.push(tuning[i]+f);
   options.push(opts);
  }
  search(0,[],[],0);
 }
 function search(i,a,pcs,cost){
  if(a.length==n||i==6){
   if(a.length<2)return;
   var v=100*a.length-cost-1.8*Math.abs(a[0]-(root-12))+(a[0]%12==lowest%12?26:0);
   for(var k=0;k<wanted.length;k++)if(contains(pcs,wanted[k]))v+=65-k*4;
   if(v>score){score=v;best=a.slice()}return;
  }
  if(i-a.length<7-n)search(i+1,a,pcs,cost+(a.length?1:0));
  for(var z=0;z<options[i].length;z++){
   var p=options[i][z];if(a.length&&p<=a[a.length-1])continue;
   a.push(p);pcs.push(p%12);search(i+1,a,pcs,cost+.65*(p-tuning[i]));a.pop();pcs.pop();
  }
 }
 cache[key]=best.slice();return best;
}
function voiced(c){
 var root=60+(c[0]>6?c[0]-12:c[0])+shiftKey+oct*12;
 var n=c[3],kind=c[2],src=tones[c[1]].slice(0,n),a=[],i,t;
 for(i=0;i<src.length;i++)a.push(root+src[i]%12);
 a.sort(num);invert(a,c[4]);
 if(kind==5)return guitar(root,src.map(function(v){return root+v}),n,a[0]);
 var bass=a[0];
 if(kind==3||kind==4){
  var left=[bass-12];
  if(n>=5)left.push(bass);
  if(kind==4){left[0]-=12;if(left.length==2)left[1]-=12;}
  var upper=[];
  for(i=1;i<a.length;i++)upper.push(a[i]);
  if(n>=5&&upper.length>n-left.length){
   var omit=-1;for(i=0;i<upper.length;i++)if(mod(upper[i]-root,12)==7)omit=i;
   if(omit>=0)upper.splice(omit,1);else left.pop();
  }
  if(kind==4&&upper.length>2)upper[upper.length-1]+=12;
  a=left.concat(upper);
 }else if(kind==1){
  for(i=1;i<a.length;i+=2)a[i]+=12;a.sort(num);
 }else if(kind==2&&a.length>=3){a[a.length-2]-=12;a.sort(num)}
 for(i=0;a.length<n&&i<64;i++){
  t=root+src[i%src.length]%12+12*(1+Math.floor(i/src.length));
  if(!contains(a,t))a.push(t);
 }
 a.sort(num);
 // Keep the bass in place. Lift the highest one, two or three voices.
 for(i=0;i<Math.min(c[7]||0,n-1);i++)a[n-1-i]+=12;
 while(a[0]<24)for(i=0;i<a.length;i++)a[i]+=12;
 while(a[a.length-1]>117)for(i=0;i<a.length;i++)a[i]-=12;
 return a;
}
function generate(){
 var result=[],start=offset,range=contextData.time_selection||contextData.selection||{};
 if(typeof range.start_time=='number')start+=range.start_time;
 else if(typeof range.start=='number')start+=range.start;
 for(var i=0;i<chords.length;i++){
  var c=chords[i],a=voiced(c),beats=durations[c[5]],stroke=c[6];
  if(stroke==2)a.reverse();
  var gap=stroke?Math.min(stroke==3?.085:.025,beats*.52/Math.max(1,a.length-1)):0;
  for(var j=0;j<a.length;j++){
   var delay=gap*j;
   result.push({pitch:a[j],start_time:start+delay,duration:beats*.98-delay,velocity:Math.max(55,99-j*3+(i%2?-4:0)),mute:0,probability:1,velocity_deviation:0,release_velocity:64});
  }
  start+=beats;
 }
 return {notes:result};
}
function dictionary(name){
 if(inlet==1){try{contextData=JSON.parse(new Dict(name).stringify())}catch(e){contextData={}}return}
 var d=new Dict();d.parse(JSON.stringify(generate()));lastOut=d;outlet(0,'dictionary',d.name);
}
var ink=0x17191e,base=0x2e343d,muted=0xa6b3c2,white=0xf1ede3,accent=0x77ead5,warm=0xffc373;
function colour(c){g.set_source_rgba((c>>16)/255,((c>>8)&255)/255,(c&255)/255,1)}
function rect(x,y,w,h,c){colour(c);g.rectangle_rounded(x,y,w,h,2,2);g.fill()}
function text(t,x,y,col,size){t=String(t);colour(col);g.set_font_size(size||10);g.move_to(x-g.text_measure(t)[0]/2,y);g.show_text(t)}
function button(x,y,w,h,t,on,size){rect(x,y,w,h,on?accent:base);text(t,x+w/2,y+h/2+3.4,on?ink:white,size||10)}
function nameOf(c){return keys[mod(c[0]+shiftKey,12)]+(c[1]==0?'':c[1]==1?'m':quality[c[1]])}
function menuInfo(){
 var c=chords[selected];
 if(menu=='Shape')return [styles,2,c[2]];
 if(menu=='Root')return [keys,4,mod(c[0]+shiftKey,12)];
 if(menu=='Chord')return [quality,4,c[1]];
 if(menu=='Length')return [times,3,c[5]];
 if(menu=='Strum')return [strokes,2,c[6]];
 if(menu=='Presets')return [bank.map(function(p){return p[0]}),2,which];
 if(menu=='Invert'){var z=[];for(var i=0;i<Math.min(c[3],tones[c[1]].length);i++)z.push(i==0?'Root':'Inv '+i);return [z,2,c[4]]}
 return [[],1,-1];
}
function paint(){
 g.select_font_face('Arial',0,1);rect(0,0,152,147,ink);
 if(menu){
  text(menu,49,13,warm,11);button(107,1,43,16,'Back',false,10);
  if(menu=='Setup'){
   var captions=['Key shift','Octave','Start beat'],val=[shiftKey,oct,offset+1];
   for(var z=0;z<3;z++){var y=23+24*z;text(captions[z],32,y+14,white,10);button(65,y,22,20,'-');text(val[z],107,y+14,accent,11);button(128,y,22,20,'+')}
   button(3,99,146,20,'Undo / Redo',false,10);button(3,123,146,20,'Duplicate selected',false,10);return;
  }
  var q=menuInfo(),w=152/q[1],h=Math.min(33,128/Math.ceil(q[0].length/q[1]));
  for(var i=0;i<q[0].length;i++)button(i%q[1]*w+1,19+Math.floor(i/q[1])*h,w-2,h-2,q[0][i],i==q[2],menu=='Chord'?9:10);
  return;
 }
 var c=chords[selected],p=Math.floor(selected/4)*4;
 button(1,1,16,16,'<');text(bank[which][0],65,13,warm,11);button(113,1,16,16,'>');button(131,1,20,16,'...');
 for(var j=0;j<4;j++){
  var index=p+j,x=1+33*j,slot=chords[index];
  if(!slot){button(x,20,31,40,index==chords.length?'+':'',false,13);continue}
  rect(x,20,31,40,index==selected?accent:0x414951);rect(x+1,21,29,38,0x1b222a);
  var a=voiced(slot);
  for(var l=0;l<a.length;l++){
   var yy=43-clip(Math.round((a[l]-28)*.32),0,20);
   rect(x+3+l*25/a.length,yy,Math.max(2,23/a.length),2.5,index==selected?accent:muted);
  }
  text(index+1,x+6,29,warm,8);
  var label=nameOf(slot);text(label,x+15.5,56,index==selected?accent:white,label.length>=7?6:label.length>=5?8:9);
 }
 button(134,20,17,19,'+',false,13);button(134,41,17,19,'-',false,13);
 button(1,63,33,18,keys[mod(c[0]+shiftKey,12)],false,11);
 button(36,63,62,18,quality[c[1]],false,11);
 button(100,63,51,18,'Inv '+c[4]);
 button(1,83,77,19,styles[c[2]],false,11);
 button(80,83,19,19,'-');text(voiced(c).length+'n',115,96,accent,11);button(132,83,19,19,'+');
 button(1,104,48,18,times[c[5]]);button(51,104,56,18,strokes[c[6]]);button(109,104,42,18,'All',all);
 button(1,125,50,19,chords.length>4?(p?'1 - 4':'5 - 8'):'Undo');
 if(c[2]==5)text('6 strings',101,138,warm,10);
 else{button(53,125,18,19,'-');text('Lift '+c[7],102,138,warm,10);button(133,125,18,19,'+')}
}
function choose(i){
 if(menu=='Presets'){remember();init(i);update();return}
 if(menu=='Root')edit(0,mod(i-shiftKey,12));
 else edit({Chord:1,Shape:2,Invert:4,Length:5,Strum:6}[menu],i);
}
function undo(){if(!undoData)return;var a=getvalueof();restore(undoData);undoData=a;update()}
function add(){
 if(chords.length>=8)return;
 remember();chords.splice(selected+1,0,chords[selected].slice());selected++;update()
}
function onclick(x,y,but,cmd,shift){
 var c=chords[selected];
 if(menu){
  if(y<19){menu='';g.redraw();return}
  if(menu=='Setup'){
   if(y>=121){add();return}
   if(y>=97){undo();return}
   if(y<23||y>94||x<65||x>=87&&x<128)return;
   remember();var d=x<87?-1:1,z=Math.floor((y-23)/24);
   if(z==0)shiftKey=clip(shiftKey+d,-11,11);
   if(z==1)oct=clip(oct+d,-2,2);
   if(z==2)offset=clip(offset+d,0,64);
   notifyclients();g.redraw();outlet(1,'bang');return;
  }
  var q=menuInfo(),h=Math.min(33,128/Math.ceil(q[0].length/q[1])),i=Math.floor((y-19)/h)*q[1]+Math.floor(x*q[1]/152);
  if(i>=0&&i<q[0].length)choose(i);return;
 }
 if(y<19){
  if(x<18||x>=112&&x<130){remember();init(mod(which+(x<18?-1:1),bank.length));update();return}
  menu=x>=130?'Setup':'Presets';
 }else if(y<62){
  if(x>=133){
   if(y<40)add();
   else if(chords.length>1){remember();chords.splice(selected,1);selected=Math.min(chords.length-1,selected);update()}
   return;
  }
  var n=Math.floor(selected/4)*4+Math.min(3,Math.floor(x/33));
  if(n<chords.length)selected=n;
  else if(n==chords.length){add();return}
 }else if(y<82)menu=x<35?'Root':x<99?'Chord':'Invert';
 else if(y<103){
  if(x<79)menu='Shape';
  else if(x<100||x>=131){edit(3,clip(c[3]+(x<100?-1:1),2,c[2]==5?6:8));return}
 }else if(y<124){
  if(x<50)menu='Length';else if(x<108)menu='Strum';else all=!all;
 }else if(x<52){
  if(chords.length>4)selected=selected<4?4:0;else{undo();return}
 }else if(c[2]!=5){edit(7,clip(c[7]+(x<73?-1:1),0,3));return}
 g.redraw();
}
