autowatch=1;inlets=1;outlets=1;
var page=0;function knob(j){var i=j==9?0:j==0?1:page==0?j+1:7+page*8+j;return i==9?31:i==31?9:i}
function clock(i){return i==(verb?3:1)?12:i==25?14:i==30?15:0}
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
 txt('StillRoom',57,19,white,15);
 for(j=0;j<3;j++){rect(2+j*37,26,35,23,j==page?0x235550:0x141719);txt(['MAIN','TONE','GATE'][j],20+37*j,41,j==2&&v[13]?0xffb36b:white,10)}
 rect(115,7,673,42,0x080f10);
 txt('<',130,33,white,16);txt(bank[idx][0],211,32,glow,13,1);txt('>',292,33,white,16);
 for(j=0;j<3;j++){var x=355+94*j,h=j+(page==2?3:0);txt(d[h+10][0].toUpperCase(),x,21,0x96a4a4,9);txt(choices[h][v[h+10]]+' +',x,38,glow,11,1)}
 for(j=0;j<2;j++){txt(j?'R':'L',601,25+13*j,white,9);for(var k=0;k<21;k++)rect(611+5*k,18+13*j,4,8,20*Math.log(levels[j])/Math.LN10>=2*k-40?(k>18?0xff8866:glow):0x192b2c)}
 txt('MIX',753,23,lock?0xffbc71:white,10);txt(lock?'HELD':'LOCK',753,37,lock?0xffbc71:white,10);
 for(j=0;j<10;j++){
 var i=knob(j),u=40+80*j,r=i<2?29:22,ang=norm(i)*4.8-2.4;
 if(i==23){rect(u-34,85,68,42,v[i]?0x206052:0x121718);txt('FREEZE',u,101,white,11);txt(v[i]?'HOLD':'OFF',u,118,glow,11);continue} txt(d[i][0].toUpperCase(),u,68,white,10);
 circle(u,111,r+2,0x090909);circle(u,108,r+1,0x848588);
 for(k=r;k>0;k--){var grey=(i<2?155:49)+Math.round(44*k/r);circle(u,108-(r-k)*.22,k,grey*65793)}
 col(i<2?0x151617:white);g.set_line_width(2.4);g.move_to(u+Math.sin(ang)*r*.5,108-Math.cos(ang)*r*.5);g.line_to(u+Math.sin(ang)*(r-2),108-Math.cos(ang)*(r-2));g.stroke();
 txt(clock(i)&&v[clock(i)]?choices[clock(i)-10][v[clock(i)]]:(v[i].toFixed((verb&&(i==1||i==17))||i==19?2:0)+d[i][3]),u,155,glow,11,1)
 }}
function onclick(x,y){drag=-1;if(y<52){
 if(x<113&&y>23){page=Math.min(2,Math.floor(x/37));g.redraw();return}
 if(x>=115&&x<308){var m=v[0];idx=(idx+(x<150?15:1))%bank.length;v=bank[idx].slice(1);if(lock)v[0]=m;sync()}
 else if(x>=725)lock=1-lock;
 else if(x>=308&&x<308+94*3){var i=Math.floor((x-308)/94)+(page==2?3:0);v[i+10]=(v[i+10]+1)%choices[i].length;emit(i+10)}
 notifyclients();g.redraw();return}
 drag=knob(Math.floor(x/80)%10);if(drag==23){v[23]=1-v[23];emit(23);drag=-1;notifyclients();g.redraw();return}start=norm(drag);sy=y}
function ondrag(x,y,but,cmd,shift){if(!but){drag=-1;return}var i=drag;if(i<0)return;
 if(clock(i)&&v[clock(i)]){v[clock(i)]=0;emit(clock(i))}
 var t=Math.max(0,Math.min(1,start+(sy-y)/(shift?900:165)));
 v[i]=+(d[i][1]+(d[i][2]-d[i][1])*Math.pow(t,i==1||i==4||i==5?2:1)).toFixed((verb&&(i==1||i==17))||i==19?2:0);
 emit(i);notifyclients();g.redraw()}
function ondblclick(x,y){if(y>=52){var i=knob(Math.floor(x/80)%10);v[i]=bank[idx][i+1];emit(i);notifyclients();g.redraw()}}
