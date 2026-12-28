const vm=require('vm'),fs=require('fs'),assert=require('assert')
for(let name of ['MoonHallII','TideEchoII']){
 let s={notifyclients(){},arrayfromargs:Array.from,outlet(_,a){assert(a[1]>=0&&a[1]<=1)},mgraphics:new Proxy({text_measure:()=>[12]}, {get:(o,k)=>o[k]||(()=>{})})}
 vm.runInNewContext(fs.readFileSync('../../ableton/max-for-live/SoundingsII/'+name+'Panel.js','utf8'),s)
 for(let z=0;z<3;z++)for(let i=0;i<16;i++){s.onclick(20+37*z,35);assert.equal(s.page,z);s.paint();s.onclick(292,25);s.sync();let a=s.getvalueof();for(let j=0;j<10;j++){s.onclick(40+j*80,110);s.ondrag(40+j*80,80,1);s.paint()}s.setvalueof(...a);assert.deepEqual(s.getvalueof(),a)}
 s.onclick(750,20);let mix=s.v[0];s.onclick(292,25);assert.equal(mix,s.v[0]);console.log(name,'passed')
}
