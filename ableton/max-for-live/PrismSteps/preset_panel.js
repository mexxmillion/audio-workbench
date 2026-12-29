// Shared preset browser for Prism Steps and Prism Steps 4.
// Each hex digit marks a zero-based sixteenth. A slash separates bars.
// Header: name, tempo hint, swing. Rows: kick, snare, closed, open, clap, rim, tom, crash.
var grooves=[
 ['House',124,8,'048c','4c','13579bdf','26ae','4c','7/f','/d','0'],
 ['Deep House',120,19,'048c/048bc','4c','03578bdf','26ae','c','39/39f','/d',''],
 ['Tech House',127,12,'048c','4c','03578bdf','26ae','4c','1ab/1a','7/7f','0'],
 ['Trance',138,0,'048c','4c','01345789bcdf','26ae','4c','7f','/def','0'],
 ['Progressive',128,4,'048c','4c','13579bdf','26ae','c','3b/37b','a/af','0'],
 ['Techno',134,2,'048c','/4c','02468ace','7f','4c','39b','25ad/25a','0'],
 ['UK Garage',132,26,'07a/069f','4c','02367abef','5d','4c','39/3b','/a',''],
 ['Dubstep',140,5,'036b/026af','8','024679ce','5d','8','7/f','/de','0'],
 ['Drum & Bass',174,0,'0a/03a','4c','024689ae','7f','c','36b/36bd','/e','0'],
 ['Breakbeat',134,10,'036a/038b','4c','02368abef','5d','4','79/79b','/ef','0'],
 ['Hip Hop',90,24,'037a/0279b','4c','024678ace','b/f','c','3d/37d','',''],
 ['Trap',144,9,'03a/06be','8','024567ace/01246789acdef','b','8','f/3','/d','0'],
 ['Rock',120,0,'028a/028ab','4c','02468ace','/f','','','/def','0'],
 ['Indie',113,5,'038b/0368b','4c','02468ac','e','/c','7/7d','/f','0'],
 ['Funk',105,14,'036ab/039a','4c','01235689abcd','7e','c','3b/39f','/d',''],
 ['Disco',118,7,'048c','4c','01345789bcdf','26ae','4c','39/39b','/f','0'],
 ['Reggaeton',96,0,'048c','36be','02468ace','/f','3b','6e','/a',''],
 ['Starter Beat',120,0,'048c','4c','0248acf','6e','c','b','','0']
];
var lowLines=[
 ['House bass',124,9,'..0...4...0...6.','..0...4...03..4.'],
 ['Trance roll',138,0,'.070.070.047.070','.070.070.470.640'],
 ['Deep pulse',120,16,'..0..04...0..6..','..0..04...3..40.'],
 ['Garage sub',132,24,'0..4..0...6..0..','0..4...0.3...64.'],
 ['Half time',140,0,'0.....0...4..6..','0..7..0....3..4.'],
 ['Starter Riff',120,0,'','']
];
var browserOpen=false,bassTab=false,loadedName='Current pattern',lastPattern='',notice='',saveSnapshot=null;
function presetSoundOff(){
 if(extended){stop();outlet(2,'bang');}
 else outlet(1,'bang');
}
function presetStart(){
 old=getvalueof();old.selection=lane;drag=null;
 presetSoundOff();mode=0;page=0;lane=7;
}
function presetDone(name){
 loadedName=name;lastPattern=getvalueof().join(',');notice='';changed();
}
function chooseGroove(i){
 var p=(bassTab?lowLines:grooves)[i];if(!p)return;
 presetStart();init(false);speed=1;len=32;
 if(bassTab){
  if(i==5)bass();
  else{
   melodic=mono=1;swing=p[2];
   for(var a=0;a<8;a++)rows[a][0]=43-a;
   var seq=p[3]+p[4];
   for(var j=0;j<32;j++){
    var ch=seq.charAt(j);if(!ch||ch=='.')continue;
    var r=rows[7-Number(ch)];
    r[2+j]=[1,j%4==2?115:j%2?83:101,100,i==1?55:84];
    if(i!=1&&seq.charAt(j+1)=='.')resizeNote(r,j,2);
    if(i==3&&(j==13||j==29)&&seq.charAt(j+1)!='.')slides[j]=1;
   }
  }
 }else if(i==17){init(true);len=16;}
 else{
  if(extended)swing=p[2];
  var lanes=[7,5,3,1,4,6,2,0];
  for(var k=0;k<8;k++){
   var bars=p[k+3].split('/');
   for(var b=0;b<2;b++){
    var hits=bars[b%bars.length];
    for(var n=0;n<hits.length;n++){
     var pos=parseInt(hits.charAt(n),16);
     var velocity=[pos%4?98:118,115,pos%2?62:pos%4?88:75,95,88,57,81,96][k];
     rows[lanes[k]][2+16*b+pos]=[1,velocity+((pos*3+b*5+k)%9)-4,100,k==3?92:65];
    }
   }
  }
 }
 presetDone(p[0]);
}
function presetButton(x,w,title,on){
 tile(x,5,w,23,on?mint:0x313d50,1);label(title,x+w/2,20,on?ink:white,11);
}
function drawBrowser(){
 var w=extended?954:800,cell=(w-16)/6;
 tile(0,0,w,168,ink,1);g.select_font_face('Arial',0,1);
 presetButton(8,67,'Drums',!bassTab);
 if(extended)presetButton(80,62,'Bass',bassTab);
 var title=notice||loadedName+(lastPattern&&lastPattern!=getvalueof().join(',')?'  *':'');
 label(title.substr(0,40),Math.floor((w-226+(extended?148:82))/2),20,0xffd579,12);
 presetButton(w-225,75,'Save As...',false);presetButton(w-145,65,'Load...',false);presetButton(w-75,67,'Done',true);
 var bankList=bassTab?lowLines:grooves;
 for(var i=0;i<bankList.length;i++){
  var p=bankList[i],x=8+i%6*cell,y=34+Math.floor(i/6)*44,h=hues[(Math.floor(i/6)*2+1)%8];
  var sel=loadedName==p[0];
  tile(x,y,cell-5,40,sel?0x344956:0x242d40,1);
  tile(x,y+5,3,30,sel?mint:h,1);
  label(p[0],x+(cell-5)/2,y+15,sel?mint:white,12);
  label(p[1]+' bpm',x+28,y+31,grey,10);
  var step=(cell-66)/16;
  for(var j=0;j<16;j++){
   var active=bassTab?(i==5?'0368bcf'.indexOf(j.toString(16))>=0:p[3].charAt(j)!='.'):p[3].split('/')[0].indexOf(j.toString(16))>=0;
   tile(x+56+j*step,y+(active?23:27),step-1,active?9:4,active?h:0x4a5871,1);
  }
 }
 if(bassTab){
  label('Use a bass instrument on this track. The pattern plays in C minor.',w/2,105,white,13);
  label('Done returns to the editor. Change key, scale or octave there.',w/2,128,grey,12);
 }
}
function browseClick(x,y){
 var w=extended?954:800;
 if(y<32){
  if(x<76||extended&&x<143){bassTab=x>=76;notice='';}
  else if(x>=w-77)browserOpen=false;
  else if(x>=w-147){notice='Select a pattern file';outlet(extended?4:3,'bang');}
  else if(x>=w-227){saveSnapshot=getvalueof();notice='Choose a file name';outlet(extended?3:2,'bang');}
 }else if(x>=8&&x<w-8&&y>=34&&y<166){
  var c=(w-16)/6;if((x-8)%c<c-5&&(y-34)%44<40)chooseGroove(Math.floor((x-8)/c)+6*Math.floor((y-34)/44));
 }
 g.redraw();
}
function fileName(path){return String(path).split(/[\\/:]/).pop().replace(/\.(json|txt)$/i,'')}
function cancelpreset(){notice='';saveSnapshot=null;g.redraw()}
function writepreset(){
 var path=arrayfromargs(arguments).join(' '),f;
 if(!saveSnapshot)return;
 try{
  var text=JSON.stringify({format:'PrismSteps',version:1,pattern:saveSnapshot});
  f=new File(path,'write','TEXT');if(!f.isopen)throw Error();
  f.position=0;f.writestring(text);if(f.position!=text.length)throw Error();
  f.eof=f.position;f.close();
  lastPattern=saveSnapshot.join(',');loadedName=fileName(path);notice='Saved   '+loadedName;
 }catch(e){if(f&&f.isopen)f.close();notice='Save failed. Try another folder.'}
 saveSnapshot=null;g.redraw();
}
function validPattern(a){
 if(!(a instanceof Array)||a.length<73||a.length>1163)return false;
 for(var j=0;j<a.length;j++)if(typeof a[j]!='number'||!isFinite(a[j])||a[j]!=Math.floor(a[j]))return false;
 var m=a[0]==-3,k=m?75:5;
 if(!m&&a[0]!=-2||a[1]<0||a[1]>2||a[2]<1||a[2]>64||a[3]<1||a[3]>16||a[4]<-1||a[4]>=a[3]||a.length!=k+68*a[3])return false;
 if(m){
  var lo=[0,0,0,0,-1,0],hi=[1,1,11,5,4,40];
  for(j=0;j<6;j++)if(a[5+j]<lo[j]||a[5+j]>hi[j])return false;
  for(j=11;j<75;j++)if(a[j]<0||a[j]>143)return false;
 }
 for(var i=0;i<a[3];i++){
  if(a[k]<0||a[k]>127||a[k+1]<0||a[k+1]>1||a[k+2]<0||a[k+2]>64||a[k+3]<0||a[k+3]>100)return false;
  k+=4;
  for(j=0;j<64;j++){
   var z=a[k++];if(z<0||z>0x7fffff||((z>>9)&127)>100||(z>>16)>100)return false;
  }
 }
 return true;
}
function readpreset(){
 var path=arrayfromargs(arguments).join(' '),f;
 try{
  f=new File(path,'read');if(!f.isopen||f.eof>32000||!f.eof)throw Error();
  var data=JSON.parse(f.readstring(f.eof));f.close();
  var a=data.pattern;
  if(data.format!='PrismSteps'||data.version!==1||!validPattern(a))throw Error();
  if(!extended&&a[0]==-3){notice='Open this file in Prism Steps 4';g.redraw();return}
  presetStart();restore(a);presetDone(fileName(path));notice='Loaded   '+loadedName;
 }catch(e){if(f&&f.isopen)f.close();notice='Invalid file. Pattern unchanged.'}
 g.redraw();
}
