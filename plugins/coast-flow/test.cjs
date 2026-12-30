const fs=require('fs'),vm=require('vm'),assert=require('assert');
const sent=[];let sel=12;
const c={mgraphics:new Proxy({},{get:()=>()=>{}}),Task:class{cancel(){} repeat(){}},LiveAPI:class{constructor(){this.id=sel}get(){return "Frequency"}},arrayfromargs:a=>Array.from(a),notifyclients(){},outlet(...a){sent.push(a)}};
vm.createContext(c);vm.runInContext('var spec='+fs.readFileSync('spec.json','utf8')+';\n'+fs.readFileSync('panel.js','utf8'),c);
c.sync();assert.equal(sent.length,58);
for(let mode=0;mode<4;mode++){
 c.v[0]=mode;
 for(let pg=0;pg<3;pg++){c.pg=pg;c.paint();assert(c.areas.length>10)}
}
c.onclick(50,45);sel=17;c.watch();assert.equal(c.maps[0][0],"Frequency");
assert.deepEqual(sent.pop(),[2,'slot0','id',17]);c.onclick(245,40);c.ondrag(245,18,1);
assert.deepEqual(sent.pop(),[1,'slot0',.78,.22]);
const a=c.getvalueof();c.setvalueof(...a);assert.deepEqual(a,c.getvalueof());
c.paint();c.onclick(50,45);assert.deepEqual(sent.pop(),[2,'slot0','id',0]);
console.log('Panel, eight-slot mapping, range, recall and release OK')
