const vm=require('vm'),fs=require('fs'),assert=require('assert');
const store={context:{time_selection:{start_time:2}}},messages=[];
class Dict{constructor(n){this.name=n||'output'}parse(x){store[this.name]=JSON.parse(x)} stringify(){return JSON.stringify(store[this.name])}}
const s={Dict,notifyclients(){},outlet(...m){messages.push(m)},arrayfromargs:a=>Array.from(a),mgraphics:new Proxy({},{get:()=>()=>[0]})};
vm.runInNewContext(fs.readFileSync('prism_voices.js','utf8'),s);
for(let k=0;k<s.bank.length;k++){
 s.init(k);s.paint();let a=s.getvalueof();s.init(0);s.setvalueof(...a);assert.deepEqual(s.getvalueof(),a);
 assert(s.generate().notes.every(n=>n.pitch>=0&&n.pitch<128&&n.duration>0&&n.velocity>0&&n.velocity<=127));
}
let count=0,miss=0;
for(let q=0;q<s.quality.length;q++)for(let style=0;style<6;style++)for(let root=0;root<12;root++)for(let n=2;n<=(style==5?6:8);n++){
 const a=s.voiced([root,q,style,n,0]);
 assert(a.length>=2&&a.length<=n,JSON.stringify({root,q,style,n,a}));
 if(a.length!=n){miss++;assert(style==5)}
 assert(a.every((p,j)=>p>=0&&p<128&&(!j||p>a[j-1])&&s.tones[q].some(v=>(p-root-v)%12===0)),JSON.stringify({root,q,style,n,a}));count++;
}
console.log(count,'voicings checked. Guitar with fewer strings:',miss);
s.init(0);let click=s.onclick;
click(144,25);assert.equal(s.chords.length,5);click(144,48);assert.equal(s.chords.length,4);
click(20,25);click(48,70);click(51,108);assert.equal(s.chords[0][1],21);click(130,112);click(30,90);click(111,61);assert(s.chords.every(c=>c[2]==3));
s.inlet=1;s.dictionary('context');s.inlet=0;s.dictionary('input');assert.equal(store.output.notes[0].start_time,2);
assert.deepEqual(messages.pop(),[0,'dictionary','output']);
const bytes=fs.readFileSync('Prism Voices.amxd');assert.equal(bytes.toString('ascii',8,12),'nagg');assert.equal(bytes.length-32,bytes.readUInt32LE(28));const p=JSON.parse(bytes.subarray(32,-1)).patcher;assert.equal(p.lines.length,4);
console.log('Profiles, clicks, restore, note dictionary and generator container passed')
s.init(1);click(143,134);assert.equal(s.chords[0][7],1);assert.equal(s.voiced(s.chords[0]).pop(),84);
click(125,112);click(143,134);assert(s.chords.every(c=>c[7]===2));
for(let i=0;i<5;i++)click(145,26);
assert.equal(s.chords.length,8);let eight=s.getvalueof();s.init(11);s.setvalueof(...eight);assert.deepEqual(s.getvalueof(),eight);
for(let k=0;k<32;k++)for(let inv=0;inv<s.tones[k].length;inv++)for(let sty=0;sty<6;sty++)for(let lift=0;lift<=3;lift++){
 const a=s.voiced([0,k,sty,sty==5?6:8,inv,6,0,lift]);assert(a.length>1&&a.every((p,i)=>p>=0&&p<=127&&(!i||p>a[i-1])));
}
console.log('Lift, eight slots, inversion and range checks passed')
