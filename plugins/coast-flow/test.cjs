const fs=require('fs'),vm=require('vm'),assert=require('assert');
let sel=12;
const sent=[];
const g=new Proxy({text_measure:t=>[t.length*6,10]},{get:(o,k)=>o[k]||((...a)=>{for(const x of a)if(typeof x==='number')assert(Number.isFinite(x),k)})});
const c={mgraphics:g,Task:class{cancel(){} repeat(){}},LiveAPI:class{constructor(){this.id=sel}get(){return "Frequency"}},arrayfromargs:a=>Array.from(a),notifyclients(){},outlet(...a){sent.push(a)}};
vm.createContext(c);vm.runInContext('var spec='+fs.readFileSync('spec.json','utf8')+';\n'+fs.readFileSync('panel.js','utf8'),c);
function click(x,y){c.paint();c.onclick(x,y,1,0,0,0);c.paint()}
function gesture(x,y,toX,toY){click(x,y);c.ondrag(toX,toY,1);c.ondrag(toX,toY,0);c.paint()}
c.sync();assert.equal(sent.length,108);
const old=c.getvalueof().slice(0,74);
for(let mode=0;mode<4;mode++){
 click(12+mode*62,12);assert.equal(c.val("mode"),mode);
 for(let pg=0;pg<2;pg++){
  click(pg?872:811,10);
  assert.equal(c.pg,pg);
  for(const [x,y,w,h] of c.areas)assert(x>=0&&x+w<=914&&y>=0&&y+h<=169);
  assert(c.areas.some(a=>a[4]==='pad'));
  assert.equal(c.areas.filter(a=>a[4]==='map').length,pg?8:0);
 }
}
click(12,12);click(811,10);click(756,10);assert.deepEqual(sent.pop(),[0,'strike']);
gesture(55,76,55,57);assert.equal(c.val("rate"),0);
click(53,113);assert.equal(c.menu,c.id.rate);click(36,34);assert.equal(c.val("rate"),1);
click(630,13);assert.equal(c.val("units"),1);
gesture(390,78,509,47);assert.equal(c.val("curve"),100);assert.equal(c.val("skew"),99);
for(let j=0;j<4;j++){
 let x=532+j*98,on=c.active(j);click(x,40);assert.notEqual(c.active(j),on);click(x,40);assert.equal(c.active(j),on)
}
click(532,40);gesture(589,154,589,130);let amt=c.val('driveHi');click(532,40);assert(!c.active(0));
const bypass=c.getvalueof();c.setvalueof(...bypass);click(532,40);assert.equal(c.val('driveHi'),amt);
click(152,14);gesture(15,57,225,132);assert.equal(c.val('count0'),0);assert.equal(c.val('count7'),5);
click(870,12);click(580,42);sel=17;c.watch();assert.equal(c.maps[0][0],"Frequency");
assert.deepEqual(sent.pop(),[2,'slot0','id',17]);gesture(650,45,650,23);
assert.deepEqual(sent.pop(),[1,'slot0',.78,.22]);
const a=c.getvalueof();c.setvalueof(...a);assert.deepEqual(a,c.getvalueof());
click(580,42);assert.deepEqual(sent.pop(),[2,'slot0','id',0]);
c.setvalueof(...old);assert.deepEqual(old,c.getvalueof().slice(0,74));
c.enginetempo(125);assert.equal(c.bpm,125);c.enginetempo(120);c.signature(6,8);assert.equal(c.bar,3);
console.log('Inline layout, clock, envelope, modules, grid, mappings and legacy recall passed');
assert.equal(c.outlets,4);
sent.length=0;
c.nativecontrol(c.id.filter,7);
assert.equal(c.val('filter'),7);
assert.deepEqual(sent,[[0,'setting',24,7]]);
c.nativecontrol(c.id.fire,1);assert.deepEqual(sent.pop(),[0,'strike']);
c.put(24,0);assert.deepEqual(sent.pop(),[3,'ctl24',0]);
for(let i=0;i<8;i++){
 c.nextmap(1);assert.equal(c.armed,i);sel++;c.watch();
 assert.deepEqual(sent.pop(),[2,'slot'+i,'id',sel]);
 c.maps[i][1]=90;c.maps[i][2]=20;c.ranges(i);
 assert.deepEqual(sent.pop(),[1,'slot'+i,-.7,.9]);
}
c.nextmap(1);assert.equal(c.armed,-1);
console.log('Native controls, eight simultaneous slots and inverted ranges passed');
c.setvalueof(...old);
function pickTime(key,n){
 c.menu=c.id[key];c.paint();
 let items=c.areas.filter(a=>a[4]==='option');
 for(let [x,y,w,h] of items)assert(x>=0&&x+w<=914&&y>=0&&y+h<=169);
 let [x,y]=items[n];click(x+4,y+4)
}
for(let i=0;i<24;i++){
 pickTime('rate',i);
 assert.equal(c.val('rate'),i%8);assert.equal(c.val('feel'),Math.floor(i/8));
 if(i===20){assert.equal(c.num(c.id.rate),'1/8D');assert.equal(c.speed(),4/3)}
}
for(let key of ['base','every','span']){
 for(let i=0;i<7;i++){
  pickTime(key,(key==='span'?9:5)+i);
  assert.equal(c.beats(c.id[key]),6/(64>>i));
 }
}
console.log('Dotted rate, length, cycle and step menus passed');

c.enginetempo(125);c.put(c.id.timing,0);pickTime('rate',7);
assert.equal((c.speed()*c.bpm/60).toFixed(2),'0.52');
assert.equal((60/(c.speed()*c.bpm)).toFixed(3),'1.920');
c.enginetempo(0);assert.equal(c.bpm,125);
