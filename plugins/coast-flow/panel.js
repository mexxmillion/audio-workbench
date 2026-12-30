inlets=1;outlets=3;
var g=mgraphics;g.init();g.relative_coords=0;g.autofill=0;
var v=[],id={},pg=0,areas=[],drag=null,env=1,lastNote=-1,armed=-1,previous="",maps=[],poll=new Task(watch,this),toast="";
for(var ii=0;ii<spec.length;ii++){v.push(spec[ii][4]);id[spec[ii][0]]=ii}
for(ii=0;ii<8;ii++)maps.push(["",0,100]);
var mint=0x53edda,orange=0xff926c,sky=0x68caff,lav=0xc09aff,white=0xf3f4f7,dim=0xbfc2cb,bg=0x27292f,card=0x383a40,dark=0x2c2e34;
function color(c){g.set_source_rgba((c>>16)/255,((c>>8)&255)/255,(c&255)/255,1)}
function box(x,y,w,h,c){color(c);g.rectangle(x,y,w,h);g.fill()}
function txt(s,x,y,c,z){color(c);g.select_font_face("Arial","normal","bold");g.set_font_size(z||11);g.move_to(x,y);g.show_text(String(s))}
function line(x,y,u,w,c,l){color(c);g.set_line_width(l||1);g.move_to(x,y);g.line_to(u,w);g.stroke()}
function getvalueof(){var a=v.slice();for(var i=0;i<8;i++)a.push(maps[i][1],maps[i][2],encodeURIComponent(maps[i][0])||"-");return a}
function setvalueof(){
 var a=arrayfromargs(arguments);if(a.length<spec.length)return;
 for(var i=0;i<v.length;i++)v[i]=Math.max(spec[i][2],Math.min(spec[i][3],Number(a[i])||0));
 for(i=0;i<8;i++){var j=v.length+3*i;if(a.length>j+2)maps[i]=[a[j+2]=="-"?"":decodeURIComponent(a[j+2]),a[j],a[j+1]]}
 sync();
}
function sendval(i){outlet(0,"setting",i,v[i])}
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
  outlet(2,"slot"+armed,"id",n);maps[armed][0]=s;armed=-1;poll.cancel();notifyclients();g.redraw();
 }
 }catch(e){}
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
function field(k,x,y,w,c,label){
 var i=id[k],s=spec[i],q=v[i],name=label||s[1],num=s[6].length?s[6][q]:String(Math.round(q*10)/10)+s[5];
 if(q>=1000&&s[5]==" Hz")num=(q/1000).toFixed(1)+"k";
 box(x,y,w,38,dark);txt(name,x+5,y+13,dim,10);txt(num,x+5,y+29,c,w<66?10:11);
 if(!s[6].length)box(x+3,y+36,(w-6)*(q-s[2])/(s[3]-s[2]),2,c);
 else txt("›",x+w-10,y+13,c);
 hit(x,y,w,38,i,0)
}
function pulse(t){
 var w=val("units")?Math.min(1,val("ms")*.001*(val("timing")?val("hz"):64/Math.pow(2,val("rate")))):val("width")/100;
 t=((t+val("phase")/360)%1)/w;if(t>=1)return 0;
 var peak=val("skew")/100,a=Math.pow(t<peak?t/peak:(1-t)/(1-peak),Math.pow(2,-val("curve")/34));
 var s=val("shape")/100,b=.5-.5*Math.cos(a*Math.PI),u=Math.min(1,a*(1+15*s));
 return s<0?b+(a-b)*(-s):b+(u*u*(3-2*u)-b)*s;
}
function paint(){
 areas=[];box(0,0,914,169,bg);
 for(var i=0;i<5;i++)box(8+i*5,5+i*2,3,20-i*4,mint);
 txt("C O A S T   F L O W",43,20,white,12);
 for(i=0;i<3;i++){var x=193+i*83;box(x,4,79,23,i==pg?mint:card);txt(["PULSE","EFFECTS","MAP   /   8"][i],x+13,20,i==pg?bg:white,11);hit(x,4,79,23,"page",i)}
 txt(armed>=0?"Click a parameter in Live":pg==2?"Click a mapping to clear it":pg==1?"Drag min and max to set depth":"Click choices  /  Drag values",452,19,dim,11);
 box(637,11,157,8,dark);box(637,11,157*env,8,mint);
 box(806,4,99,23,orange);txt("FIRE",843,20,bg);hit(806,4,99,23,"fire",0);
 if(pg==0){
  box(6,31,363,133,card);box(374,31,534,133,card);
  var mode=val("mode");
  field("mode",11,36,111,mint);
  if(mode!=3)field("source",126,36,113,mint);
  else txt("MIDI   "+(lastNote<0?"—":lastNote),138,59,lav);
  field("mix",243,36,120,sky);
  if(mode==2){
   field("base",11,78,74,sky);field("steps",11,120,74,sky);
   for(i=0;i<8;i++){x=90+i*34;
    for(var j=0;j<6;j++){var on=val("count"+i)==j,y=77+j*14;
     box(x,y,32,13,on?(i<val("steps")?mint:dim):dark);txt([1,2,3,4,6,8][j],x+12,y+10,on?bg:dim,10);hit(x,y,32,13,"step",i*6+j)}
   }
  }else if(mode==3){
   field("span",11,78,111,lav);field("key",126,78,113,lav);field("vel",243,78,120,lav);
   txt("Add Coast Link before the instrument to send notes.",14,144,white,11)
  }else{
   field("timing",11,78,83,mint);field(val("timing")?"hz":"rate",98,78,81,mint);
   field("feel",183,78,87,mint);field("swing",274,78,89,mint);
   if(!mode){field("span",11,120,83,orange);field("every",98,120,81,orange);field("bend",183,120,87,orange)}
   if(val("source")==1||val("source")==5)field("threshold",274,120,89,lav);
   if(mode)txt("Cycle locks playback to the grid.",14,145,dim)
  }
  box(380,36,522,79,dark);
  for(i=0;i<16;i++)box(380+i*32.625,36,1,79,0x41454d);
  for(i=1;i<4;i++)box(380,36+i*20,522,1,0x41454d);
  color(orange);g.set_line_width(1.8);g.move_to(380,110-68*pulse(0));
  for(i=1;i<523;i++)g.line_to(380+i,110-68*pulse(i/522));g.stroke();
  color(lav);g.ellipse(375+522*val("skew")/100,70-.34*val("curve"),10,10);g.fill();hit(380,36,522,80,"pad",0);
  var a=["units",val("units")?"ms":"width","skew","curve","shape","smooth","phase"];
  for(i=0;i<7;i++)field(a[i],380+75*i,120,72,orange,i==0?"Unit":"")
 }else if(pg==1){
  for(i=0;i<4;i++){
   x=6+i*227;var c=[orange,sky,mint,lav][i],k=["drive","tone","amp","room"][i];
   box(x,31,222,133,card);box(x,31,222,2,c);txt(["DRIVE","FILTER","VOLUME","REVERB"][i],x+8,51,c,12);
   field(["input","filter","clip","decay"][i],x+6,68,99,c);
   if(i==1)field("res",x+111,68,104,c);
   else for(j=0;j<22;j++){
    var f=Math.pow(j/21,Math.pow(2,-val(k+"Exp")/50)),a1=val(k+"Lo"),a2=val(k+"Hi"),h=(a1+f*(a2-a1)+(i==2?80:0))/(i==2?86:100);
    box(x+114+j*4.5,105-h*36,3,1+h*36,c)
   }
   field(k+"Lo",x+6,120,67,c,"Min");field(k+"Hi",x+77,120,67,c,"Max");field(k+"Exp",x+148,120,67,c,"Curve")
  }
 }else{
  for(i=0;i<8;i++){
   x=7+(i%2)*453;y=32+Math.floor(i/2)*33;box(x,y,446,30,card);
   txt("0"+(i+1),x+8,y+20,dim);box(x+34,y+3,188,24,dark);
   txt(armed==i?"Cancel mapping":maps[i][0]?maps[i][0].slice(0,22)+"   ×":"+ Map",x+43,y+20,armed==i?orange:mint);
   hit(x+34,y+3,188,24,"map",i);
   for(j=0;j<2;j++){var u=x+229+107*j;txt((j?"MAX   ":"MIN   ")+maps[i][j+1]+"%",u+6,y+20,j?lav:sky);hit(u,y,105,30,"range",i*2+j)}
  }
 }
}
function onclick(x,y,but,cmd,shift){
 drag=null;
 for(var j=0;j<areas.length;j++){
  var a=areas[j];if(x<a[0]||x>=a[0]+a[2]||y<a[1]||y>=a[1]+a[3])continue;
  var i=a[4],n=a[5];
  if(i=="page"){pg=n;armed=-1;poll.cancel()}
  else if(i=="fire")outlet(0,"strike");
  else if(i=="map")mapclick(n);
  else if(i=="range")drag=[i,y,maps[Math.floor(n/2)][1+n%2],n];
  else if(i=="step"){i=id["count"+Math.floor(n/6)];v[i]=n%6;sendval(i)}
  else if(i=="pad"){drag=[i];ondrag(x,y,1)}
  else if(spec[i][6].length){var len=spec[i][6].length;v[i]=(v[i]+len+(shift?-1:1))%len;sendval(i)}
  else drag=[i,y,v[i]];
  notifyclients();g.redraw();return
 }
}
function ondrag(x,y,but,cmd,shift){
 if(!but){drag=null;return}if(!drag)return;
 var i=drag[0],dy=drag[1]-y;
 if(i=="pad"){v[id.skew]=Math.max(1,Math.min(99,Math.round((x-380)*100/522)));v[id.curve]=Math.max(-100,Math.min(100,Math.round((75-y)/.34)));sendval(id.skew);sendval(id.curve)}
 else if(i=="range"){var n=drag[3],k=Math.floor(n/2);maps[k][1+n%2]=Math.min(100,Math.max(0,Math.round(drag[2]+dy)));ranges(k)}
 else{var s=spec[i],r=s[0]=="smooth"||s[0]=="hz"||s[0]=="decay"?10:1;v[i]=Math.min(s[3],Math.max(s[2],Math.round((drag[2]+dy*(s[3]-s[2])/(shift?1200:140))*r)/r));sendval(i)}
 notifyclients();g.redraw()
}
