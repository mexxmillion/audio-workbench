const fs=require('fs'),vm=require('vm'),assert=require('assert');
let now=0,tasks=[],events=[],seed=1234;
class Task{
 constructor(fn){this.fn=fn}
 schedule(delay){this.at=now+delay;tasks.push(this)}
 cancel(){tasks=tasks.filter(t=>t!==this)}
 freepeer(){}
}
function until(t){while(tasks.length){tasks.sort((a,b)=>a.at-b.at);if(tasks[0].at>t)break;let task=tasks.shift();now=task.at;task.fn()}now=t}
const s={Task,Math:Object.create(Math),arrayfromargs:a=>Array.from(a),notifyclients(){},outlet(i,[p,v]){assert(i===0&&p>=0&&p<128&&v>=0&&v<128);events.push([now,p,v])},mgraphics:new Proxy({text_measure:t=>[t.length*6]}, {get:(o,k)=>o[k]||(()=>{})})};
s.Math.random=()=>((seed=seed*16807%2147483647)/2147483647);
vm.runInNewContext(fs.readFileSync('volt_arp.js','utf8'),s);
function start(k){s.stop();now=0;events=[];s.latch=0;s.loadPatch(k)}
function tick(i,bpm=125){until(i*15000/bpm);s.list(i*120,bpm,1)}
function balanced(){
 let on=new Set();
 for(let [t,p,v] of events){if(v){assert(!on.has(p));on.add(p)}else assert(on.delete(p))}
 assert(!on.size&&!tasks.length&&!s.pending.length);
}
function vlq(n){let a=[n&127];while(n>>=7)a.unshift(128|(n&127));return a}
function midi(){
 let track=[0,255,81,3,7,83,0],prev=0;
 for(let [ms,p,v] of events){let pos=Math.round(ms);track.push(...vlq(pos-prev),144,p,v);prev=pos}
 track.push(...vlq(3840-prev),255,47,0);
 return Buffer.from([...Buffer.from('MThd'),0,0,0,6,0,0,0,1,1,224,...Buffer.from('MTrk'),0,0,track.length>>8,track.length&255,...track])
}
const clips=[];
for(let k=0;k<s.presets.length;k++){
 start(k);s.key(s.previewKey(),110);if(s.mode){s.key(39,90);s.key(43,104)}
 let save=s.getvalueof();s.loadPatch(0);s.setvalueof(...save);assert.deepEqual(s.getvalueof(),save);
 for(let i=0;i<32;i++){tick(i);s.paint()}
 until(3840);s.stop();balanced();assert(k==11?!events.length:events.length>0);
 if(k!=11&&process.argv[2]){let name=s.presets[k][0];fs.writeFileSync(process.argv[2]+'/'+name+'.mid',midi());clips.push({name,events})}
}
if(process.argv[2])fs.writeFileSync(process.argv[2]+'/notes.json',JSON.stringify(clips));
start(11);s.key(36,110);s.key(40,90);s.mode=1;
for(let i=0;i<4;i++)s.steps[i][0]=2;
s.steps[0][2]=3;s.steps[1][0]=4;s.steps[1][5]=1;s.steps[2][3]=1;
for(let i=0;i<4;i++)tick(i);
until(500);s.stop();balanced();
assert.deepEqual(events.filter(a=>a[2]).map(a=>a[1]),[36,36,36,48,40,36]);
assert(events.findIndex(a=>a[0]==360&&a[2])<events.findIndex(a=>a[1]==40&&!a[2]));
start(1);s.key(38,110);tick(0);tick(1);s.key(38,0);until(1000);balanced();
start(0);s.latch=1;s.key(36,100);s.key(36,0);tick(1);until(150);assert(s.voice>=0);s.key(47,100);assert.deepEqual(s.notes,[47]);s.control(123,0);balanced();
for(let speed=0;speed<3;speed++)for(let bpm of [70,125,190]){
 start(9);s.rate=speed;s.swing=40;s.key(36,127);s.key(48,127);
 for(let i=0;i<128;i++){until(i*7500/bpm);s.list(i*60,bpm,1)}
 s.stop();balanced()
}
start(0);let before=s.getvalueof();s.onclick(805,73);assert.equal(s.len,32);s.onclick(783,16);assert.deepEqual(s.getvalueof(),before);
for(let i=0;i<7;i++){s.onclick(135+i*96,150);s.onclick(127,126);s.ondrag(127,96,1);s.ondrag(127,96,0);s.paint()}
const raw=fs.readFileSync('Volt Arp.amxd'),patch=JSON.parse(raw.subarray(32,-1)).patcher;
assert.equal(raw.readUInt32LE(28),raw.length-32);
assert.equal(patch.boxes[0].box.filename,'volt_arp.js');
assert.equal(patch.lines.length,26);
const wires=patch.lines.map(({patchline:p})=>p.source.join(":")+"-"+p.destination.join(":"));
for(let w of ["obj-7:0-obj-8:0","obj-8:0-obj-9:0","obj-9:0-obj-1:0","obj-1:0-obj-10:0","obj-10:0-obj-11:0","obj-5:0-obj-1:0","obj-15:0-obj-1:0"])assert(wires.includes(w));
console.log('PASS • preset recall, output, timing, slide order, latch, panic, queue cancellation, loop, undo, lane editing and device wiring');

for(let k=0;k<9;k++){
 start(0);s.onclick(200,15);assert(s.picker);s.paint();
 s.onclick(134+115*(k%7),46+41*Math.floor(k/7));assert.equal(s.patch,k+12);
 s.onclick(35,39);assert(s.previewing);for(let i=0;i<16;i++)tick(i);until(1920);
 const spec=s.photos[k][2];assert.equal(events.length,2*[10,12,8,10,12,11,16,8,4][k]);
 spec.forEach(([pos,offset,length,v],i)=>{
   assert.deepEqual(events[i*2],[pos*120,s.previewKey()+offset,v]);
   assert.deepEqual(events[i*2+1],[(pos+length)*120-2,s.previewKey()+offset,0])
 });
 s.key(38,99);assert(!s.previewing);assert.deepEqual(s.notes,[38]);s.stop();balanced()
}
console.log("All 9 photo presets passed note, pitch, length, velocity, preview and keyboard takeover checks")
for(let k of [1,21,22,23,24,25,26,27]){
 start(k);
 if(k>=21){s.onclick(200,14);s.onclick(138+(k-21)*115,144);assert.equal(s.patch,k)}
 s.onclick(821,152);s.paint();
 const old=s.steps[0][1];s.onclick(130,122);assert.equal(s.steps[0][1]>=110,old<110);
 s.onclick(783,16);assert.equal(s.steps[0][1],old);
 s.key(36,65);
 let count=0;
 for(let i=0;i<16;i++){
  const row=s.steps[i],next=s.steps[(i+1)%16];
  if(row[3]){assert(row[0]&&next[0]&&row[0]!=next[0]);count++}
 }
 for(let i=0;i<=16;i++)tick(i);
 until(1970);s.stop();balanced();
 let held=new Set(),overlaps=[];for(let [t,p,v] of events){if(v){if(held.size)overlaps.push(t);held.add(p)}else{if(held.size==2)assert(t-overlaps.at(-1)>4);held.delete(p)}}
 assert.equal(overlaps.length,count);
 assert(events.some(e=>e[2]>=110));
}
start(21);s.audition();tick(0);tick(1);until(126);assert(s.tail>=0);s.stop();balanced();
console.log('Acid presets, soft input accents, timed overlaps, stop during glide OK')
