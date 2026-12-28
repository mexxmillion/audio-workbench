var verb=0,data=[[["Mix", 0, 100, "%"], ["Time", 10, 2000, " ms"], ["Feedback", 0, 100, "%"], ["Offset", -30, 30, "%"], ["Low cut", 20, 1000, " Hz"], ["High cut", 1200, 20000, " Hz"], ["Drive", 0, 100, "%"], ["Motion", 0, 100, "%"], ["Width", 0, 150, "%"], ["Duck", 0, 100, "%"], ["Mode", 0, 3, ""], ["Colour", 0, 2, ""], ["Clock", 0, 7, ""]], [["Stereo", "Ping Pong", "Dual", "Cascade"], ["Tape", "Bucket", "Digital"], ["Free", "1/16", "1/8 T", "1/8", "1/8 D", "1/4", "1/4 D", "1/2"]], [["Amber Reel", 26, 375, 39, 0, 120, 7400, 31, 13, 105, 8, 0, 0, 4], ["Vocal Slap", 18, 102, 8, 0, 220, 4800, 45, 6, 82, 12, 0, 0, 0], ["Glass Bounce", 28, 250, 47, 0, 130, 16000, 0, 0, 110, 10, 1, 2, 3], ["Dub Spring", 31, 420, 76, 3, 210, 3900, 55, 28, 105, 20, 0, 1, 5], ["Wide Guitars", 23, 26, 12, 0, 150, 9600, 19, 22, 140, 0, 2, 0, 0], ["Shuffle Keys", 26, 310, 42, 14, 200, 9000, 22, 8, 118, 18, 2, 0, 3], ["Triplet Run", 20, 180, 38, 0, 290, 13000, 0, 0, 100, 26, 3, 2, 2], ["Faded Cassette", 29, 485, 54, -4, 240, 4400, 65, 57, 94, 0, 2, 1, 0], ["After Hours", 31, 600, 63, 0, 215, 8000, 24, 17, 120, 65, 1, 0, 6], ["Crystal Rain", 35, 700, 68, 0, 300, 18000, 0, 4, 135, 30, 3, 2, 7]]];
autowatch=1;inlets=1;outlets=1;
var d=data[0],choices=data[1],bank=data[2],v=bank[0].slice(1),idx=0,lock=0,g=mgraphics,drag=-1,sy=0,start=0,levels=[0,0];
g.init();g.relative_coords=0;g.autofill=0;
var glow=verb?0xa2f9ca:0x77f9ff,white=0xe6e5e1;
function col(c,a){g.set_source_rgba((c>>16)/255,((c>>8)&255)/255,(c&255)/255,a===undefined?1:a)}
function rect(x,y,w,h,c){col(c);g.rectangle(x,y,w,h);g.fill()}
function circle(x,y,r,c){col(c);g.ellipse(x-r,y-r,r*2,r*2);g.fill()}
function txt(s,x,y,c,size,mono){g.select_font_face(mono?'Menlo':'Helvetica Neue');g.set_font_size(size);col(c);g.move_to(x-g.text_measure(s)[0]/2,y);g.show_text(s)}
function norm(i){return Math.pow(Math.max(0,(v[i]-d[i][1])/(d[i][2]-d[i][1])),i==1||i==4||i==5?.5:1)}
function emit(i){outlet(0,[i+1,norm(i)])}
function sync(){for(var i=0;i<v.length;i++)emit(i);g.redraw()}
function meter(c,x){levels[c]=Math.max(x,levels[c]*.7);g.redraw()}
function getvalueof(){return [idx,lock].concat(v)}
function setvalueof(){var a=arrayfromargs(arguments);if(a.length!=v.length+2)return;idx=a[0];lock=a[1];v=a.slice(2);sync()}
function paint(){
 rect(0,0,800,169,0x252629);
 for(var j=0;j<169;j++){col(0xffffff,.012*(j*17%5));g.rectangle(0,j,800,1);g.fill()}
 txt(verb?'MoonHall':'TideEcho',59,26,white,19);txt('S O U N D I N G S',59,42,0xffb36b,9);
 rect(115,7,673,42,0x080f10);
 txt('<',130,33,white,16);txt(bank[idx][0],211,32,glow,13,1);txt('>',292,33,white,16);
 for(j=0;j<choices.length;j++){var x=355+94*j;txt(d[j+10][0].toUpperCase(),x,21,0x96a4a4,9);txt(choices[j][v[j+10]]+' +',x,38,glow,11,1)}
 for(j=0;j<2;j++){txt(j?'R':'L',601,25+13*j,white,9);for(var k=0;k<21;k++)rect(611+5*k,18+13*j,4,8,20*Math.log(levels[j])/Math.LN10>=2*k-40?(k>18?0xff8866:glow):0x192b2c)}
 txt('MIX',753,23,lock?0xffbc71:white,10);txt(lock?'HELD':'LOCK',753,37,lock?0xffbc71:white,10);
 for(j=0;j<10;j++){
 var i=j==9?0:j+1,u=40+80*j,r=i<2?29:22,ang=norm(i)*4.8-2.4;
 txt(d[i][0].toUpperCase(),u,68,white,10);
 circle(u,111,r+2,0x090909);circle(u,108,r+1,0x848588);
 for(k=r;k>0;k--){var grey=(i<2?155:49)+Math.round(44*k/r);circle(u,108-(r-k)*.22,k,grey*65793)}
 col(i<2?0x151617:white);g.set_line_width(2.4);g.move_to(u+Math.sin(ang)*r*.5,108-Math.cos(ang)*r*.5);g.line_to(u+Math.sin(ang)*(r-2),108-Math.cos(ang)*(r-2));g.stroke();
 txt(!verb&&i==1&&v[12]?choices[2][v[12]]:(v[i].toFixed(verb&&i==1?2:0)+d[i][3]),u,155,glow,11,1)
 }}
function onclick(x,y){drag=-1;if(y<52){
 if(x>=115&&x<308){var m=v[0];idx=(idx+(x<150?9:1))%bank.length;v=bank[idx].slice(1);if(lock)v[0]=m;sync()}
 else if(x>=725)lock=1-lock;
 else if(x>=308&&x<308+94*choices.length){var i=Math.floor((x-308)/94);v[i+10]=(v[i+10]+1)%choices[i].length;emit(i+10)}
 notifyclients();g.redraw();return}
 drag=(Math.floor(x/80)+1)%10;start=norm(drag);sy=y}
function ondrag(x,y,but,cmd,shift){if(!but){drag=-1;return}var i=drag;if(i<0)return;
 if(!verb&&i==1&&v[12]){v[12]=0;emit(12)}
 var t=Math.max(0,Math.min(1,start+(sy-y)/(shift?900:165)));
 v[i]=+(d[i][1]+(d[i][2]-d[i][1])*Math.pow(t,i==1||i==4||i==5?2:1)).toFixed(verb&&i==1?2:0);
 emit(i);notifyclients();g.redraw()}
function ondblclick(x,y){if(y>=52){var i=(Math.floor(x/80)+1)%10;v[i]=bank[idx][i+1];emit(i);notifyclients();g.redraw()}}
