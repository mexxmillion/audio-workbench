const vm=require('vm'),assert=require('assert'),events=[];
const s={mgraphics:new Proxy({},{get:(o,k)=>o[k]||(()=>[0])}),notifyclients(){},arrayfromargs:a=>Array.from(a),outlet:(i,e)=>events.push([...e])};
vm.runInNewContext(require('fs').readFileSync('prism_steps.js','utf8'),s);
const click=s.onclick;
click(530,12);click(310,12);click(90,159);s.ondrag(195,159,0);
s.paint();
const pattern=s.getvalueof();
assert.equal(pattern.length,549);
for(let j=0;j<16;j++)s.list(j*120,120,1);
assert.deepEqual(events,[[36,102,465]]);
click(145,12);click(90,57);s.ondrag(90,57,0);s.paint();
s.list(0,120,1);assert.deepEqual(events.pop(),[36,127,465]);
click(310,12);click(105,159);
assert(!s.joined(s.rows[7],1));
click(600,12);assert(s.joined(s.rows[7],1));
s.setvalueof(...pattern);assert.deepEqual(s.getvalueof(),pattern);
console.log('tie, velocity, split, undo, state OK')
click(662,34);assert.equal(s.rows.length,9);assert.equal(s.lane,8);s.paint();
click(774,34);assert.equal(s.rows.length,8);click(600,12);assert.equal(s.rows.length,9);
click(680,80);s.ondrag(680,-16,0);assert.equal(s.len,64);
click(655,102);assert.equal(s.rows[s.lane].limit,63);
click(775,148);assert.equal(s.rows[s.lane].limit,0);
click(90,12);click(780,57);assert.equal(s.page,16);
click(90,47);assert.equal(s.rows[8][18][0],1);
click(716,34);assert.equal(s.rows.length,10);assert.equal(s.rows[9][18][0],1);
click(675,147);assert.equal(s.rows[9][18][0],0);assert.equal(s.rows[8][18][0],1);
while(s.rows.length<16)s.addRow(true);
s.paint();let saved=s.getvalueof();s.init(true);s.setvalueof(...saved);assert.deepEqual(s.getvalueof(),saved);
s.init(false);s.len=16;s.rows[0].limit=5;s.rows[0][2][0]=1;events.length=0;
for(let j=0;j<32;j++)s.list(j*120,120,1);
assert.equal(events.length,7);s.rows[0].chance=0;s.list(0,120,1);assert.equal(events.length,7);
console.log('row, page, length, odds, restore OK');

s.page=0;click(35,12);click(90,47);s.ondrag(90,35,0);
assert.equal(s.duration(s.rows[0],0),4);s.paint();
click(90,47);s.ondrag(90,55,0);assert.equal(s.duration(s.rows[0],0),2);
console.log('note resize OK')
