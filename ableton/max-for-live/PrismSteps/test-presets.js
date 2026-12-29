const fs=require('fs'),vm=require('vm'),assert=require('assert'),path=require('path'),os=require('os');
const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'prism-test-'));
class File{
 constructor(file,mode){this.path=file;this.position=0;this.isopen=mode=='write'||fs.existsSync(file);this.eof=fs.existsSync(file)?fs.statSync(file).size:0}
 close(){this.isopen=false}
 writestring(text){fs.writeFileSync(this.path,text);this.position=text.length}
 readstring(n){return fs.readFileSync(this.path,'utf8').slice(0,n)}
}
const all=[];
for(const ext of [false,true]){
 const events=[],s={File,arrayfromargs:a=>Array.from(a),mgraphics:new Proxy({},{get:()=>()=>[0]}),notifyclients(){},outlet:(i,e)=>events.push([i,e])};
 const title=ext?'Prism Steps 4':'Prism Steps',raw=fs.readFileSync(title+'.amxd');
 const patch=JSON.parse(raw.subarray(32,-1)).patcher;
 vm.runInNewContext(fs.readFileSync(patch.boxes[0].box.filename,'utf8'),s);
 all.push(s);
 const w=patch.devicewidth,click=s.onclick;
 click(490,13);assert(s.browserOpen);s.paint();
 for(const bass of ext?[false,true]:[false]){
  click(bass?100:35,16);
  const lib=bass?s.lowLines:s.grooves;assert.equal(lib.length,bass?6:18);
  for(let i=0;i<lib.length;i++){
   let p=lib[i];
   click(25+i%6*(w-16)/6,45+44*Math.floor(i/6));s.paint();
   assert.equal(s.loadedName,p[0]);assert(s.validPattern(s.getvalueof()));
   if(bass){assert(s.melodic&&s.mono);assert.equal(p[3].length+p[4].length,i==5?0:32)}
   else{
    assert(!s.melodic);assert(s.rows[7][2][0]||i==7);
    if(i!=17)for(let a of p.slice(3))assert(/^[0-9a-f]*(\/[0-9a-f]*)?$/.test(a));
   }
   const a=s.getvalueof(),file=path.join(tmp,title+' '+p[0]+'.txt');
   click(w-200,17);assert.deepEqual(events.pop(),[ext?3:2,'bang']);s.writepreset(file);assert(s.notice.startsWith('Saved'));
   if(process.argv[2]){const dir=path.join(process.argv[2],title);fs.mkdirSync(dir,{recursive:true});fs.copyFileSync(file,path.join(dir,(bass?'Bass - ':'Drums - ')+p[0]+'.txt'));}
   s.init(false);click(w-120,17);assert.deepEqual(events.pop(),[ext?4:3,'bang']);s.readpreset(file);assert(s.notice.startsWith('Loaded'));assert.deepEqual(a,s.getvalueof());
  }
 }
 click(w-40,15);assert(!s.browserOpen);s.paint();
 while(s.rows.length<16)s.addRow(true);
 s.rows[0].limit=33;s.rows[0].chance=97;s.rows[0][64]=[3,125,96,87];s.len=64;s.solo=2;
 if(ext){s.locks[45]=1;s.slides[2]=1;s.late[50]=33;s.swing=34}
 const file=path.join(tmp,title+'.txt'),orig=s.getvalueof();
 click(490,13);click(w-200,17);s.writepreset(file);s.chooseGroove(1);s.readpreset(file);assert.deepEqual(orig,s.getvalueof());
 click(w-40,15);click(605,12);assert.notDeepEqual(orig,s.getvalueof());click(605,12);assert.deepEqual(orig,s.getvalueof());
 for(let t of ['{}','bad','',JSON.stringify({format:'PrismSteps',version:1,pattern:[-2,0,0,0]})]){
  let f=path.join(tmp,'bad.txt');fs.writeFileSync(f,t);s.readpreset(f);assert.deepEqual(s.getvalueof(),orig);assert(s.notice.startsWith('Invalid'))
 }
 for(const {patchline:l} of patch.lines){
  assert(patch.boxes.find(b=>b.box.id===l.source[0]).box.numoutlets>l.source[1]);
  assert(patch.boxes.find(b=>b.box.id===l.destination[0]).box.numinlets>l.destination[1]);
 }
 console.log(title,'preset grid, save/load, maximum state, undo, invalid file and routing passed');
}
all[1].readpreset(path.join(tmp,'Prism Steps.txt'));assert.equal(all[1].rows.length,16);assert.equal(all[1].melodic,0);
all[0].readpreset(path.join(tmp,'Prism Steps 4.txt'));assert(all[0].notice.includes('Prism Steps 4'));
for(let f of fs.readdirSync(tmp))fs.unlinkSync(path.join(tmp,f));fs.rmdirSync(tmp);
