const vm=require('vm'),assert=require('assert'),events=[];
const s={mgraphics:new Proxy({},{get:(o,k)=>o[k]||(()=>[0])}),notifyclients(){},arrayfromargs:a=>Array.from(a),outlet:(i,e)=>events.push([...e])};
vm.runInNewContext(require('fs').readFileSync('prism_four.js','utf8'),s);
const click=s.onclick;
assert.equal(s.melodic,0);assert.equal(s.mono,0);
click(530,12);click(310,12);click(183,159);s.ondrag(270,159,0);
s.paint();
const pattern=s.getvalueof();
assert.equal(pattern.length,619);
for(let j=0;j<16;j++)s.list(j*120,120,1);
assert.deepEqual(events,[[36,102,465]]);
click(145,12);click(183,57);s.ondrag(183,57,0);s.paint();
s.list(0,120,1);assert.deepEqual(events.pop(),[36,127,465]);
click(310,12);click(195,159);
assert(!s.joined(s.rows[7],1));
click(600,12);assert(s.joined(s.rows[7],1));
s.setvalueof(...pattern);assert.deepEqual(s.getvalueof(),pattern);
console.log('tie, velocity, split, undo, state OK')
click(662,34);assert.equal(s.rows.length,9);assert.equal(s.lane,8);s.paint();
click(774,34);assert.equal(s.rows.length,8);click(600,12);assert.equal(s.rows.length,9);
click(680,80);s.ondrag(680,-16,0);assert.equal(s.len,64);
click(655,102);assert.equal(s.rows[s.lane].limit,63);
click(775,148);assert.equal(s.rows[s.lane].limit,0);
click(183,12);click(780,57);assert.equal(s.page,16);
click(183,47);assert.equal(s.rows[8][18][0],1);
click(716,34);assert.equal(s.rows.length,10);assert.equal(s.rows[9][18][0],1);
click(675,147);assert.equal(s.rows[9][18][0],0);assert.equal(s.rows[8][18][0],1);
while(s.rows.length<16)s.addRow(true);
s.paint();let saved=s.getvalueof();s.init(true);s.setvalueof(...saved);assert.deepEqual(s.getvalueof(),saved);
s.init(false);s.len=16;s.rows[0].limit=5;s.rows[0][2][0]=1;events.length=0;
for(let j=0;j<32;j++)s.list(j*120,120,1);
assert.equal(events.length,7);s.rows[0].chance=0;s.list(0,120,1);assert.equal(events.length,7);
console.log('row, page, length, odds, restore OK');

s.page=0;click(35,12);click(183,47);s.ondrag(183,35,0);
assert.equal(s.duration(s.rows[0],0),4);s.paint();
click(183,47);s.ondrag(183,55,0);assert.equal(s.duration(s.rows[0],0),2);
console.log('note resize OK')
var clock=0,tasks=[];
s.Task=function(fn){this.fn=fn;this.schedule=ms=>{this.when=clock+ms;tasks.push(this)};this.cancel=this.freepeer=()=>this.dead=true};
function advance(ms){const to=clock+ms;for(;;){const t=tasks.filter(x=>!x.dead&&x.when<=to).sort((a,b)=>a.when-b.when)[0];if(!t)break;clock=t.when;t.fn()}clock=to;}
s.bass();s.paint();events.length=0;
assert.equal(s.pitch(s.rows[7]),36);
for(let i=0;i<7;i++){s.list(i*120,120,1);advance(125)}
assert.deepEqual(events.slice(-4),[[43,95],[44,84],[43,0],[44,0]]);
s.stop();assert.equal(s.voice,-1);
click(830,34);click(900,34);assert.equal(s.pitch(s.rows[7]),37);
click(901,152);assert.equal(s.pitch(s.rows[7]),49);
click(911,100);click(183,150);assert.equal(s.locks[0],1);
let col=()=>JSON.stringify(s.rows.map(r=>r[2]));let initCol=col();
for(let k=0;k<20;k++)click(830,130);
assert.equal(col(),initCol);
click(820,80);s.ondrag(820,40,0);assert.equal(s.swing,20);
click(918,80);click(183,120);s.ondrag(183,100,0);assert.equal(s.late[0],10);
let v4=s.getvalueof();s.init(true);s.restore(v4);assert.deepEqual(s.getvalueof(),v4);
events.length=0;s.list(0,120,1);advance(10);assert.equal(events.length,0);advance(4);assert.equal(events.length,1);s.stop();assert.equal(events.length,2);
s.list(0,120,1);s.stop();advance(1000);assert.equal(events.length,2);
for(let i=0;i<9;i++){s.mode=i;s.paint()}
s.bass();s.mode=0;click(183,47);assert.equal(s.rows[7][2][0],0);
s.mono=0;click(183,159);assert.equal(s.rows[0][2][0],1);
console.log('bass, glide overlap, scale, locks, delay, swing, poly, stop OK');
s.bass();s.locks[3]=1;
for(let n=0;n<50;n++){s.vary();assert.deepEqual([...s.rows[7][5]],[1,76,100,82]);}
for(let sc=0;sc<s.scales.length;sc++)for(let key=0;key<12;key++){
 s.scale=sc;s.root=key;
 for(let r of s.rows){const pitch=s.pitch(r);assert(s.scales[sc].includes((pitch-key+120)%12));}
}
s.bass();s.swing=20;events.length=0;s.list(360,120,1);advance(24);assert.equal(events.length,0);advance(2);assert.equal(events[0][0],36);s.stop();
const raw=require('fs').readFileSync('Prism Steps 4.amxd');
assert.equal(raw.readUInt32LE(28),raw.length-32);
const patch=JSON.parse(raw.subarray(32,-1)).patcher,boxes=patch.boxes.map(x=>x.box);
assert.equal(boxes[0].filename,'prism_four.js');assert.equal(boxes[0].numoutlets,5);
for(const {patchline:l} of patch.lines){
 assert(boxes.find(b=>b.id===l.source[0]).numoutlets>l.source[1]);
 assert(boxes.find(b=>b.id===l.destination[0]).numinlets>l.destination[1]);
}
console.log('verified scale membership, random locks, swing timing, device wiring');
click(911,14);s.stop();events.length=0;
const seen=[];
s.mgraphics.show_text=t=>seen.push(t);s.paint();
for(const name of ['Kick','Rim','Snare','Clap','Closed Hat','Open Hat','Mid Tom','Crash','C1','D1','F#1']) assert(seen.includes(name),name);
const beat=s.getvalueof();
for(let i=0;i<8;i++){
 click(61,47+i*16);assert.deepEqual(events.pop(),[s.rows[i][0],92,180]);
}
assert.deepEqual(s.getvalueof(),beat);
click(131,159);s.ondrag(131,155,1);s.ondrag(131,155,1);s.ondrag(131,151,0);
assert.deepEqual(events.splice(0),[[36,92,180],[37,92,180],[38,92,180]]);
assert.equal(s.padName(s.rows[7][0]),'Snare');
click(605,14);assert.deepEqual(s.getvalueof(),beat);
click(156,159);click(103,159);assert.deepEqual(events.splice(0),[[37,92,180],[36,92,180]]);
assert.deepEqual(s.getvalueof(),beat);
click(832,12);click(131,159);click(158,159);
assert.deepEqual(events.splice(0),[[36,92,300],[38,92,300]]);
click(911,14);click(530,12);
for(let j=0;j<16;j++)click(183+29*j,159);
for(let j=0;j<16;j++)assert.equal(s.rows[7][j+2][0],1);
console.log('Drum labels, idle preview, pitch drag, +/-, undo, bass scale preview and 16 columns OK');
