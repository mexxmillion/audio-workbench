inlets=1;outlets=4;
var g=mgraphics;g.init();g.relative_coords=0;g.autofill=0;
var v=[],id={},pg=0,areas=[],drag=null,env=1,lastNote=-1,armed=-1,previous="",maps=[],poll=new Task(watch,this),menu=-1;
spec[24][6]=spec[24][6].slice(0,5).concat(["LP 24","HP 24","BP 24"]);
spec[24][3]=7;
var fromHost=false;
for(var ii=0;ii<spec.length;ii++){v.push(spec[ii][4]);id[spec[ii][0]]=ii}
for(ii=0;ii<8;ii++)maps.push(["",0,100]);
var dots=["1/64D","1/32D","1/16D","1/8D","1/4D","1/2D","1/1D"];
function extendTime(i){
 spec[i][6]=spec[i][6].concat(dots);spec[i][3]=spec[i][6].length-1
}
extendTime(id.span);extendTime(id.every);extendTime(id.base);
function beats(i){
 var n=v[i],first=i==id.span?9:5;
 if(n>=first)return 6/64*Math.pow(2,n-first);
 if(i==id.every)return bar*Math.pow(2,n-1);
 return n<4?.25*Math.pow(2,n):bar*Math.pow(2,n-5)
}
function rateLabel(n,feel){return spec[id.rate][6][n]+["","T","D"][feel]}
var mint=0x53edda,orange=0xff926c,sky=0x68caff,lav=0xc09aff,white=0xf3f4f7,dim=0xbfc2cb,bg=0x27292f,card=0x383a40,dark=0x2c2e34;
function color(c){g.set_source_rgba((c>>16)/255,((c>>8)&255)/255,(c&255)/255,1)}
function fill(x,y,w,h,c){color(c);g.rectangle(x,y,w,h);g.fill()}
function txt(s,x,y,c,z){color(c);g.select_font_face("Arial","normal","bold");g.set_font_size(z||11);g.move_to(x,y);g.show_text(String(s))}
function line(x,y,u,w,c,l){color(c);g.set_line_width(l||1);g.move_to(x,y);g.line_to(u,w);g.stroke()}
var recall=[[0,45],[1,0],[-80,0],[0,24]];
function active(j){
 if(j==1)return val("filter")>0;
 var key=["drive","tone","amp","room"][j];
 return val(key+"Lo")!=0||val(key+"Hi")!=0||(j==2&&val("clip")!=0)
}
function toggle(j){
 var key=["drive","tone","amp","room"][j],on=active(j);
 if(j==1){
  if(on)recall[j][0]=val("filter");
  put(id.filter,on?0:recall[j][0]);return
 }
 var lo=id[key+"Lo"],hi=id[key+"Hi"];
 if(on)recall[j]=[v[lo],v[hi],j==2?val("clip"):0];
 put(lo,on?0:recall[j][0]);put(hi,on?0:recall[j][1]);
 if(j==2)put(id.clip,on?0:recall[j][2]||0)
}
function getvalueof(){var a=v.slice();for(var i=0;i<8;i++)a.push(maps[i][1],maps[i][2],encodeURIComponent(maps[i][0])||"-");for(i=0;i<4;i++)a.push(recall[i][0],recall[i][1],recall[i][2]||0);return a}
function setvalueof(){
 var a=arrayfromargs(arguments);if(a.length<spec.length)return;
 for(var i=0;i<v.length;i++)v[i]=Math.max(spec[i][2],Math.min(spec[i][3],Number(a[i])||0));
 for(i=0;i<8;i++){var j=v.length+3*i;if(a.length>j+2)maps[i]=[a[j+2]=="-"?"":decodeURIComponent(a[j+2]),a[j],a[j+1]]}
 if(a.length>=v.length+36)for(i=0;i<4;i++){var off=v.length+24+i*3;recall[i]=a.slice(off,off+3)}
 sync();
}
function sendval(i){
 outlet(0,"setting",i,v[i]);
 if(!fromHost)outlet(3,"ctl"+i,v[i]);
}
function nativecontrol(i,q){
 if(i==id.fire){if(q>0)outlet(0,"strike");return}
 if(!spec[i]||!isFinite(q))return;
 fromHost=true;
 try{put(i,q)}finally{fromHost=false}
 g.redraw()
}
function ranges(i){outlet(1,"slot"+i,(maps[i][2]-maps[i][1])/100.,maps[i][1]/100.)}
function sync(){for(var i=0;i<v.length;i++)sendval(i);for(i=0;i<8;i++)ranges(i);g.redraw()}
function loadbang(){sync()}
function meter(x){env=x;g.redraw()}
function played(p,vel){if(vel>0)lastNote=p}
function selected(){return new LiveAPI("live_set view selected_parameter")}
function watch(){
 if(armed<0)return;
 try{
 var p=selected(),n=Number(p.id);
 if(n>0&&n!=previous){
  var s=String(p.get("name"));
  if(!s||s.indexOf("Flow ")==0){previous=n;return}
  outlet(2,"slot"+armed,"id",n);maps[armed][0]=s;armed=-1;poll.cancel();notifyclients();g.redraw();
 }
 }catch(e){}
}
function nextmap(q){
 if(q<=0)return;
 pg=1;menu=-1;
 if(armed>=0)mapclick(armed);
 else for(var i=0;i<8;i++)if(!maps[i][0]){mapclick(i);break}
 g.redraw()
}
function mapclick(i){
 poll.cancel();if(armed==i){armed=-1;return}
 if(maps[i][0]){outlet(2,"slot"+i,"id",0);maps[i][0]="";armed=-1;return}
 try{previous=Number(selected().id)}catch(e){previous=0}
 armed=i;poll.interval=70;poll.repeat();
}
function notifydeleted(){poll.cancel()}
function hit(x,y,w,h,key,num){areas.push([x,y,w,h,key,num])}
function val(k){return v[id[k]]}
var ink=0x1b1e24,slot=0x24282f,grid=0x343941,rose=0xff91bb;
var bpm=120,bar=4,sr=48000,spb=24000,menuX=0;
function sampleRate(x){if(x>0){sr=x;bpm=60*sr/spb}}
function beatSamples(x){if(x>0){spb=x;bpm=60*sr/spb}}
function signature(n,d){if(n>0&&d>0)bar=n*4/d}
function clamp(x,a,b){return Math.max(a,Math.min(b,x))}
function frac(x){return x-Math.floor(x)}
function ease(x){x=clamp(x,0,1);return x*x*(3-2*x)}
function mid(s,x,y,w,c,z){
 g.select_font_face("Arial","normal","bold");g.set_font_size(z||11);
 var len=g.text_measure(String(s))[0];
 txt(s,x+(w-len)/2,y,c,z)
}
function dot(x,y,r,c){color(c);g.ellipse(x-r,y-r,r*2,r*2);g.fill()}
function num(i){
 var s=spec[i],q=v[i];if(i==id.rate)return rateLabel(q,val("feel"));if(s[6].length)return s[6][q];
 if(s[5]==" Hz"&&q>=1000)return (q/1000).toFixed(1)+"k";
 if(s[5]==" dB"&&q<=-80&&i!=id.threshold)return "Mute";
 return String(Math.round(q*10)/10)+s[5]
}
function choose(k,x,y,w,c,title){
 var i=id[k];fill(x,y,w,19,ink);mid(title||num(i),x,y+13,w-10,c,11);
 line(x+w-13,y+8,x+w-10,y+11,c,1.5);line(x+w-10,y+11,x+w-7,y+8,c,1.5);
 hit(x,y,w,19,"select",i)
}
function norm(i){
 var s=spec[i];
 if(i==id.toneLo||i==id.toneHi||i==id.ms||i==id.hz)return Math.log(v[i]/s[2])/Math.log(s[3]/s[2]);
 return (v[i]-s[2])/(s[3]-s[2])
}
function field(k,x,y,w,label,c){
 var i=id[k],l=w>105?49:33;
 txt(label,x+3,y+13,dim,10);
 if(spec[i][6].length)choose(k,x+l,y,w-l,c);
 else{
  fill(x+l,y,w-l,19,ink);fill(x+l,y+17,(w-l)*norm(i),2,c);
  mid(num(i),x+l,y+13,w-l,c,10.5);hit(x,y,w,20,i,0)
 }
}
function button(label,x,y,w,c,active,key,n){
 fill(x,y,w,21,active?c:card);mid(label,x,y+14,w,active?ink:white,11);hit(x,y,w,21,key,n)
}
function dial(i){
 var x=56,y=76,u=1-norm(i),a=2.36,r=4.7;
 if(i==id.hz)u=norm(i);
 for(var j=0;j<=28;j++){
  var t=a+j*r/28,dx=Math.cos(t),dy=Math.sin(t),l=j%4?36:39;
  line(x+dx*33,y+dy*33,x+dx*l,y+dy*l,j%4?0x555e69:dim,1.4)
 }
 color(grid);g.set_line_width(5);g.arc(x,y,28,a,a+r);g.stroke();
 if(u>0){color(mint);g.arc(x,y,28,a,a+r*u);g.stroke()}
 dot(x,y,22,0x414954);
 var theta=a+r*u;line(x+11*Math.cos(theta),y+11*Math.sin(theta),x+24*Math.cos(theta),y+24*Math.sin(theta),mint,3);
 dot(x,y,5,mint);mid(i==id.rate?"RATE":"Hz",x-18,100,36,dim,9);mid(num(i),3,119,106,white,14);
 hit(4,31,104,71,"dial",i);hit(4,102,104,22,i==id.rate?"select":i,i)
}
function clock(){
 var m=val("mode"),s=val("source"),listen=s==1||s==5;
 var tabs=["Wind","LFO","Fraction","MIDI hit"];
 for(var j=0;j<4;j++)button(tabs[j],4+62*j,3,60,mint,m==j,"mode",j);
 fill(4,28,246,137,slot);
 if(m==2){
  choose("source",7,31,84,mint);field("base",94,31,85,"Step",mint);field("steps",182,31,65,"Size",mint);
  for(var i=0;i<8;i++)for(j=0;j<6;j++){
   var x=7+30*i,y=53+15*j,on=val("count"+i)==j;
   fill(x,y,29,14,on?(i<val("steps")?mint:dim):ink);
   mid([1,2,3,4,6,8][j],x,y+11,29,on?ink:dim,10);hit(x,y,30,15,"step",i*6+j)
  }
  field("swing",7,145,110,"Swing",mint);
  if(listen)field("threshold",121,145,125,"Thresh",lav);
  else mid("Pulses per step",119,158,125,dim,10);
 }else if(m==3){
  field("span",9,32,115,"Length",lav);field("vel",130,32,114,"Velocity",lav);
  field("key",9,56,115,"Key",lav);mid(lastNote<0?"Waiting for MIDI":"Note "+lastNote,130,69,114,lav);
  var key=lastNote<0?48:Math.floor(lastNote/12)*12,notes=[0,2,4,5,7,9,11];
  for(j=0;j<14;j++){var nn=key+notes[j%7]+12*Math.floor(j/7);
   fill(9+j*17,82,16,47,nn==lastNote?lav:dim)}
  for(j=0;j<13;j++)if(j%7!=2&&j%7!=6)fill(20+j*17,82,10,29,key+notes[j%7]+12*Math.floor(j/7)+1==lastNote?lav:ink);
  mid("Place Coast Link before the synth",6,152,238,dim,11)
 }else{
  dial(val("timing")?id.hz:id.rate);
  field("source",109,31,137,"Trigger",mint);
  if(!m){
   field("span",109,55,137,"Length",orange);
   if(listen)field("threshold",109,79,137,"Thresh",lav);
   else if(s==0)field("every",109,79,137,"Every",orange);
   else mid("One shot",112,93,130,dim);
   field("bend",109,103,137,"Brake",orange)
  }else{
   if(listen)field("threshold",109,55,137,"Thresh",lav);
   mid((speed()*bpm/60).toFixed(2)+" Hz",109,94,137,mint,15);
   mid(val("timing")==2?(Math.abs(speed()*bpm/60-val("hz"))>.00001?"Grid snapped":"Auto Hz"):"Repeating pulse",109,113,137,dim,10)
  }
  choose("timing",8,137,66,mint);choose("feel",78,137,78,mint);field("swing",159,137,87,"Swing",mint)
 }
}
function speed(){
 var d=32/Math.pow(2,val("rate"))*[1,1.5,2/3][val("feel")];
 if(!val("timing"))return d;
 var h=val("hz")*60/bpm,n=d*Math.pow(2,Math.round(Math.log(h/d)/Math.LN2));
 return val("timing")==2&&Math.abs(h/n-1)<.035?n:h
}
function pulse(t,sec){
 var w=val("units")?Math.min(1,val("ms")*.001/sec):val("width")/100;
 t=frac(t+val("phase")/360)/w;if(t>=1)return 0;
 var peak=val("skew")/100,a=Math.pow(t<peak?t/peak:(1-t)/(1-peak),Math.pow(2,-val("curve")/34));
 var s=val("shape")/100,b=.5-.5*Math.cos(a*Math.PI);
 return s<0?b+(a-b)*(-s):b+(ease(a*(1+15*s))-b)*s
}
function swing(t){
 var s=1+val("swing")*.005,x=2*frac(t*.5);
 return x<s?x/s:(x-s)/(2-s)
}
function envelope(){
 var m=val("mode"),rate=speed(),len=beats(id.span);
 var k=Math.pow(2,val("bend")/50),step=beats(id.base);
 var sec=60/bpm*(m==3?len:m==2?step/[1,2,3,4,6,8][val("count0")]:1/rate);
 fill(254,3,264,122,ink);
 for(var i=1;i<8;i++)line(258+32*i,39,258+32*i,120,grid);
 for(i=0;i<4;i++)line(258,42+25*i,514,42+25*i,grid);
 color(mint);g.set_line_width(1.25);
 for(i=0;i<=768;i++){
  var t=i/768,b=1-t,y;
  if(!m)y=1-(1-pulse(swing(len*rate*(1-Math.pow(b,k+1))/(k+1)),sec/Math.max(.001,Math.pow(b,k))))*ease(b/.23);
  if(m==1)y=pulse(swing(t*7),sec);
  if(m==2){
   var pos=Math.min(.99999,t)*val("steps"),n=[1,2,3,4,6,8][val("count"+Math.floor(pos))];
   y=pulse(swing(frac(pos)*n),step*60/(bpm*n))
  }
  if(m==3)y=pulse(t,sec);
  if(i)g.line_to(258+i/3,31-23*y);else g.move_to(258,31-23*y)
 }
 g.stroke();color(orange);g.set_line_width(2);
 for(i=0;i<=256;i++){y=117-75*pulse(i/256,sec);if(i)g.line_to(258+i,y);else g.move_to(258,y)}
 g.stroke();dot(263+246*val("skew")/100,80-33*val("curve")/100,5.5,rose);
 hit(254,39,264,86,"pad",0);
 var names=["Skew","Curve","Shape","Smooth","Phase"],keys=["skew","curve","shape","smooth","phase"];
 for(i=0;i<5;i++){var x=254+i*53;fill(x,128,52,37,slot);mid(names[i],x,141,52,dim,10);
  mid(num(id[keys[i]]),x,158,52,orange,11);hit(x,128,52,37,id[keys[i]],0)}
}
function visual(i,x,c){
 var y=50,w=83,h=27;
 fill(x,y,w,h,ink);
 if(i==0){
  var boost=Math.pow(10,val("input")/20);
  color(c);g.set_line_width(1.6);
  for(var j=0;j<=80;j++){var t=j/40-1,a=Math.exp(-2*t*boost*.5),f=(1-a)/(1+a);
   if(!j)g.move_to(x+1,y+13-12*f);else g.line_to(x+j+1,y+13-12*f)}
  g.stroke()
 }else if(i==1){
  var type=val("filter"),cut=.12+.76*(norm(id.toneLo)*(1-env)+norm(id.toneHi)*env);
  for(j=0;j<80;j+=2){
   var z=j/80-cut,bump=Math.exp(-z*z*130),lp=1/(1+Math.exp(z*21));
   var amp=[.6,lp,1-lp,bump,Math.abs(Math.cos(z*20))*.8,lp*lp,(1-lp)*(1-lp),bump*bump][type];
   var size=Math.min(25,2+amp*17+(type?bump*val("res")*.11:0));
   fill(x+2+j,y+26-size,1.6,size,type?c:grid)
  }
 }else for(j=0;j<20;j++){
  t=j/19;
  var height=i==2?2+22*Math.pow(t,Math.pow(2,-val("ampExp")/50)):2+22*Math.exp(-t*8/val("decay"));
  fill(x+2+j*4,y+26-height,2.5,height,i==2&&t>env?grid:c)
 }
}
function effects(){
 var colorList=[orange,sky,mint,lav],keys=["drive","tone","amp","room"],titles=["Drive","Filter","Volume","Reverb"];
 for(var i=0;i<4;i++){
  var x=522+i*98,c=colorList[i],k=keys[i];
  fill(x,28,95,137,card);fill(x,28,95,2,c);
  dot(x+10,40,5,c);if(!active(i))dot(x+10,40,3,card);
  hit(x,30,i==1?19:95,19,"toggle",i);
  if(i==1)choose("filter",x+19,31,71,c,val("filter")?"":"Filter");
  else mid(titles[i],x+12,44,80,active(i)?c:dim,12);
  visual(i,x+6,c);
  var a=["input","res","clip","decay"][i];
  field(a,x+2,79,90,["Gain","Res","Clip","Time"][i],c);
  field(k+"Exp",x+2,101,90,"Curve",c);
  field(k+"Lo",x+2,123,90,"Min",c);
  field(k+"Hi",x+2,145,90,"Max",c);
  hit(x+5,50,85,27,id[i==2?"ampExp":a],0)
 }
}
function mapping(){
 for(var i=0;i<8;i++){
  var x=522+196*Math.floor(i/4),y=29+34*(i%4);
  fill(x,y,193,32,card);txt(String(i+1),x+6,y+20,dim,10);
  fill(x+18,y+3,92,26,ink);
  var label=maps[i][0];
  if(label.length>12)label=label.substr(0,11)+"…";
  mid(armed==i?"Cancel":label?label+" ×":"+ Map",x+18,y+20,92,armed==i?rose:mint,10.5);
  hit(x+18,y+2,92,28,"map",i);
  for(var j=0;j<2;j++){
   var xx=x+112+j*40;
   mid(j?"MAX":"MIN",xx,y+11,39,dim,9);mid(maps[i][1+j]+"%",xx,y+25,39,j?lav:sky,10);
   hit(xx,y,40,32,"range",i*2+j)
  }
 }
}
function pop(){
 var arr=spec[menu][6],selected=v[menu];
 if(menu==id.rate){
  arr=[];selected+=8*val("feel");
  for(var j=0;j<24;j++)arr.push(rateLabel(j%8,Math.floor(j/8)))
 }
 var cols=Math.ceil(arr.length/8),rows=Math.ceil(arr.length/cols),w=96,h=rows>7?20:23;
 var x=clamp(menuX,3,910-w*cols),y=84-Math.floor(rows*h/2);
 areas=[];fill(x-3,y-3,w*cols+6,rows*h+6,mint);fill(x-2,y-2,w*cols+4,rows*h+4,ink);
 for(var i=0;i<arr.length;i++){
  var a=x+w*Math.floor(i/rows),b=y+(i%rows)*h;
  fill(a,b,w-1,h-1,selected==i?mint:card);
  mid(arr[i],a,b+15,w,selected==i?ink:white,12);
  hit(a,b,w,h,"option",i)
 }
}
function paint(){
 areas=[];fill(0,0,914,169,bg);clock();envelope();
 field(val("units")?"ms":"width",522,4,90,"Width",orange);
 button(val("units")?"ms":"%",615,3,32,orange,true,"unit",0);
 field("mix",651,4,87,"Mix",sky);
 button("Fire",742,3,49,rose,true,"fire",0);
 button("FX",795,3,44,mint,!pg,"page",0);button("Map 8",842,3,69,mint,pg==1,"page",1);
 if(pg)mapping();else effects();
 if(menu>=0)pop()
}
function findArea(x,y){
 for(var j=0;j<areas.length;j++){
  var a=areas[j];if(x>=a[0]&&x<a[0]+a[2]&&y>=a[1]&&y<a[1]+a[3])return a
 }
 return null
}
function put(i,q){
 var s=spec[i],r=i==id.hz||i==id.decay||i==id.smooth?10:1;
 q=clamp(Math.round(q*r)/r,s[2],s[3]);
 if(v[i]!=q){v[i]=q;sendval(i)}
}
function onclick(x,y,but,cmd,shift,opt){
 drag=null;
 var a=findArea(x,y);
 if(menu>=0){
  if(a&&a[4]=="option"){
   if(menu==id.rate){put(id.feel,Math.floor(a[5]/8));put(id.rate,a[5]%8)}
   else put(menu,a[5])
  }
  menu=-1;notifyclients();g.redraw();return
 }
 if(!a)return;
 var i=a[4],n=a[5];
 if(i=="page"){pg=n;armed=-1;poll.cancel()}
 else if(i=="fire")outlet(0,"strike");
 else if(i=="toggle")toggle(n);
 else if(i=="mode")put(id.mode,n);
 else if(i=="unit")put(id.units,1-val("units"));
 else if(i=="map")mapclick(n);
 else if(i=="range")drag=[i,y,maps[Math.floor(n/2)][1+n%2],n];
 else if(i=="step"){drag=["step"];put(id["count"+Math.floor(n/6)],n%6)}
 else if(i=="pad"){drag=[i];ondrag(x,y,1)}
 else if(i=="select"){
  if(spec[n][6].length==2)put(n,1-v[n]);
  else{menu=n;menuX=a[0]}
 }else{
  if(i=="dial")i=n;
  if(opt)put(i,spec[i][4]);else drag=[i,y,norm(i),n]
 }
 notifyclients();g.redraw()
}
function ondrag(x,y,but,cmd,shift){
 if(!but){drag=null;return}if(!drag)return;
 var i=drag[0],dy=drag[1]-y;
 if(i=="pad"){put(id.skew,(x-263)*100/246);put(id.curve,(80-y)*100/33)}
 else if(i=="range"){var n=drag[3],k=Math.floor(n/2);maps[k][1+n%2]=clamp(Math.round(drag[2]+dy),0,100);ranges(k)}
 else if(i=="step"){var a=findArea(x,y);if(a&&a[4]=="step")put(id["count"+Math.floor(a[5]/6)],a[5]%6)}
 else{
  var s=spec[i],t=clamp(drag[2]+dy*(i==id.rate?-1:1)/(shift?1060:130),0,1);
  put(i,(i==id.hz||i==id.ms||i==id.toneLo||i==id.toneHi)?s[2]*Math.pow(s[3]/s[2],t):s[2]+t*(s[3]-s[2]))
 }
 notifyclients();g.redraw()
}
