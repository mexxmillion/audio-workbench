static bool writeMidi(File file,Bank b){
 MidiMessageSequence seq;Score score;score.build(b);
 auto add=[&](MidiMessage m,int t){m.setTimeStamp(t);seq.addEvent(m);};
 add(MidiMessage::tempoMetaEvent(60000000/b.tempo),0);
 for(int i=0;i<score.count;i++){auto e=score.edges[i];add(e.v?MidiMessage::noteOn(1,e.k,(uint8)e.v):MidiMessage::noteOff(1,e.k),e.t);}
 add(MidiMessage::endOfTrack(),score.start[b.length]);
 MidiFile f;f.setTicksPerQuarterNote(480);f.addTrack(seq);MemoryOutputStream s;
 return f.writeTo(s,0)&&file.replaceWithData(s.getData(),s.getDataSize());
}
#include <bitset>
struct View:AudioProcessorEditor,private Timer{
 Prism& proc;Bank b;int selected=0,rev=0,last=-1,hover=-1;
 String title="Progression presets",status;unique_ptr<FileChooser> chooser;
 using Rect=juce::Rectangle<int>;
 struct Hit{Rect r;int id;};vector<Hit> hits;
 Colour ink{0xfff1f4fa},muted{0xffa2adbf},panel{0xff202535},mint{0xff79ebc7},purple{0xffc1acff},dark{0xff10121b};
#include "Edit.h"
 View(Prism& p):AudioProcessorEditor(p),proc(p),b(p.get()){
 setSize(980,746);startTimerHz(24);setWantsKeyboardFocus(true);focus();
 }
 void timerCallback()override{
 if(rev!=proc.revision){rev=proc.revision;b=proc.get();selected=0;drag=0;pressed=-1;undo.clear();redo.clear();focus();title="Project progression";repaint();}
 if(last!=proc.playing||(tab&&proc.head>=0)){last=proc.playing;repaint();}
 }
 void commit(bool listen=true,bool record=true){
 if(record)remember();
 proc.put(b);proc.updateHostDisplay(AudioProcessor::ChangeDetails().withNonParameterStateChanged(true));status="";
 if(listen)proc.audition=selected+1;
 repaint();
 }
 void paint(Graphics& g)override{
 hits.clear();g.fillAll(dark);
 auto txt=[&](String s,Rect r,float size,Colour col,bool bold=false,int align=Justification::centredLeft){
 g.setColour(col);g.setFont(Font(FontOptions(size,bold?Font::bold:Font::plain)));g.drawFittedText(s,r,align,1,.68f);};
 auto box=[&](int id,Rect r,String s,bool active=false,Colour accent=Colour(0xff79ebc7),float size=15){
 hits.push_back({r,id});g.setColour(active?accent:hover==id?panel.brighter(.18f):panel);
 g.fillRoundedRectangle(r.toFloat(),7);txt(s,r.reduced(5,0),size,active?dark:ink,true,Justification::centred);};
 auto heading=[&](String s,int x,int y){txt(s,{x,y,420,20},12,muted,true);};
 auto p=b.pads[selected];auto a=chord(b,p);
 for(int i=0;i<3;i++){g.setColour(i==0?mint:i==1?purple:ink);g.drawLine(26+i*8,46,38+i*8,19,4);}
 txt("PRISM",{68,11,120,42},26,ink,true);
 box(1,{202,15,267,36},title+"   ▾");
 box(2,{478,15,76,36},"Save");box(3,{562,15,76,36},"Open");
 box(4,{654,15,136,36},"Export MIDI",false);box(5,{804,15,80,36},"Loop",true);
 box(6,{892,15,64,36},"Stop");
 heading("KEY",24,70);heading("SCALE",121,70);heading("MOTION",314,70);heading("BEATS / SLOT",476,70);heading("BPM",596,70);heading(fx?"OUTPUT":"MONITOR",759,70);
 box(7,{24,94,88,36},String(keys[b.key])+"  ▾");box(8,{121,94,184,36},String(modes[b.mode])+"  ▾");
 const char* patterns[]={"Block","Pulse","Arp up","Arp wave"};
 box(9,{314,94,153,36},String(patterns[b.pattern])+"  ▾");
 box(10,{476,94,111,36},String(b.beats)+"  ▾");
 box(11,{596,94,40,36},"-");txt(String(b.tempo),{636,94,68,36},18,ink,true,Justification::centred);box(12,{704,94,40,36},"+");
 const char* tones[]={"Felt keys","Organ","Soft pad","MIDI only"};
 if(!fx)box(13,{759,94,197,36},String(tones[b.tone])+"  ▾");else txt("Track instrument",{759,94,197,36},16,mint,true);
 box(70,{24,145,114,29},"Discover",tab==0,purple);
 box(71,{145,145,114,29},"Arrange",tab==1,purple);
 box(72,{266,145,114,29},"Piano Roll",tab==2,purple);
 box(73,{400,145,76,29},"Undo");box(74,{483,145,76,29},"Redo");
 box(15,{588,145,158,29},"Smooth voicings");txt("Length",{770,146,64,28},14,muted);box(14,{834,145,122,29},String(b.length)+" slots  ▾");
 for(int i=0;i<8;i++){
 int x=24+i*117;Rect r(x,182,112,77);box(20+i,r,"",selected==i);
 auto c=selected==i?dark:i<b.length?ink:muted;
 txt(String(i+1)+"   /   MIDI "+String(36+i),{x+9,187,93,19},12,c,true);
 txt(identify(b,i)+(b.clips[i].count>=0?" *":""),{x+9,206,96,42},23,c,true);
 if(i>=b.length){g.setColour(dark.withAlpha(.52f));g.fillRoundedRectangle(r.toFloat(),7);}
 if(last==i){g.setColour(purple);g.fillRoundedRectangle(x+4,254,104,4,2);}
 }
 if(tab){
#include "Draw.h"
 }
 heading("02    SCALE CHORDS    /    REPLACE SLOT "+String(selected+1),24,276);
 for(int i=0;i<7;i++){auto q=p;q.degree=i;q.color=0;box(30+i,{24+i*134,303,128,44},String(i+1)+"    "+String(label(b,q)),i==p.degree,purple,17);}
 heading("03    VARIATIONS",24,365);
 txt("Fixed chord types in the lower row can borrow notes from outside the scale.",{248,365,708,20},14,muted);
 for(int i=0;i<16;i++){
 auto q=p;q.color=i;int x=24+i%8*117,y=391+i/8*63;
 box(40+i,{x,y,112,57},"",p.color==i,purple);
 txt(colors[i],{x+9,y+4,94,19},13,p.color==i?dark:muted);
 txt(label(b,q),{x+9,y+22,96,29},18,p.color==i?dark:ink,true);
 }
 heading("04    VOICING",24,527);heading("OCTAVE",758,527);
 for(int i=0;i<6;i++)box(60+i,{24+119*i,553,113,36},shapes[i],p.shape==i,purple);
 box(66,{758,553,48,36},"-");box(67,{908,553,48,36},"+");
 txt(String(p.oct),{806,553,102,36},18,ink,true,Justification::centred);
 if(b.clips[selected].count>=0){a.n=0;auto clip=b.clips[selected];for(int j=0;j<clip.count&&a.n<10;j++)a.v[a.n++]=clip.notes[j].k;}
 txt(b.clips[selected].count>=0?"* Custom notes. Choosing a chord or voicing replaces the edits in this slot.":"Choose a chord above or open Piano Roll to edit individual notes.",{24,666,918,25},16,muted);
 box(91,{760,698,196,32},"Drag MIDI to DAW",true);
 String notes;for(int i=0;i<a.n;i++)notes+=MidiMessage::getMidiNoteName(a.v[i],false,true,4)+"    ";
 txt(notes,{24,601,450,39},19,mint,true);
 txt(status.isEmpty()?"MIDI 36-43   /   Pads 1-8       /       Shift +/- for 10 BPM":status,{470,601,486,39},14,muted,false,Justification::centredRight);
 }
 int hit(Point<int> pt){for(auto h:hits)if(h.r.contains(pt))return h.id;return -1;}
 void mouseMove(const MouseEvent& e)override{int h=hit(e.getPosition());if(hover!=h){hover=h;setMouseCursor(h<0?MouseCursor::NormalCursor:MouseCursor::PointingHandCursor);repaint();}}
 void mouseExit(const MouseEvent&)override{hover=-1;repaint();}
 void files(int id){
 bool save=id!=3,mid=id==4;String ext=mid?".mid":".prism";
 chooser=make_unique<FileChooser>(mid?"Export progression":save?"Save progression":"Open progression",File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("Prism"+ext),"*"+ext);
 chooser->launchAsync(FileBrowserComponent::canSelectFiles|(save?FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting:FileBrowserComponent::openMode),
 [this,save,mid,ext](const FileChooser& fc){
 auto f=fc.getResult();if(f==File())return;bool ok=false;
 if(save){if(!f.hasFileExtension(ext))f=f.getSiblingFile(f.getFileName()+ext);
 if(mid)ok=writeMidi(f,b);else{MemoryOutputStream s;encode(b).writeToStream(s);ok=f.replaceWithData(s.getData(),s.getDataSize());}}
 else{MemoryBlock data;if(f.getSize()<65536&&f.loadFileAsData(data)&&decode(ValueTree::readFromData(data.getData(),data.getSize()),b)){selected=0;focus();title=f.getFileNameWithoutExtension();proc.command=-1;commit(false);ok=true;}}
 status=ok?(save?"Saved  /  ":"Loaded  /  ")+f.getFileName():"Unable to read or write file";repaint();});
 }
 void menu(int id){
 PopupMenu m;int n=0;
 auto add=[&](String s){m.addItem(++n,s);};
 if(id==1)for(auto& item:library)add(item.title);
 if(id==7)for(auto s:keys)add(s);
 if(id==8)for(auto s:modes)add(s);
 if(id==9)for(auto s:{"Block","Pulse","Arp up","Arp wave"})add(s);
 if(id==10||id==14)for(int i=1;i<=(id==10?4:8);i++)add(String(i));
 if(id==13)for(auto s:{"Felt keys","Organ","Soft pad","MIDI only"})add(s);
 m.showMenuAsync(PopupMenu::Options().withParentComponent(this),[safe=Component::SafePointer<View>(this),id](int i){
 if(!safe||!i)return;auto& v=*safe;--i;
 switch(id){
 case 1:preset(v.b,i);v.selected=0;v.title=library[i].title;break;
 case 7:v.b.key=i;break;case 8:v.b.mode=i;break;case 9:v.b.pattern=i;break;
 case 10:{Bank next=v.b;for(int n=0;n<8;n++)if(!next.clips[n].beats){if(!changeSpan(next,n,i+1))return;next.clips[n].beats=0;}next.beats=i+1;v.b=next;break;}case 13:v.b.tone=i;break;
 case 14:v.b.length=i+1;v.selected=min(v.selected,i);break;}
 v.focus();v.commit(id==1||id==7||id==8||id==13);
 });
 }
 void mouseDown(const MouseEvent& e)override{
 grabKeyboardFocus();int id=pressed=hit(e.getPosition());drag=0;
 if(id<0){if(tab==2)down(e);return;}
 if(id>=70){action(id);return;}
 if(id>=2&&id<=4){files(id);return;}
 if(id==5||id==6){proc.command=id==5?1:-1;return;}
 if(id==11||id==12){b.tempo=jlimit(40,240,b.tempo+(id==11?-1:1)*(e.mods.isShiftDown()?10:1));commit(false);return;}
 if(id==15){smooth(b);focus();commit(false);proc.command=1;return;}
 if(id<20){menu(id);return;}
 auto& p=b.pads[selected];
 if(id<30){selected=id-20;bool extend=b.length<selected+1;b.length=max(b.length,selected+1);focus();if(extend)commit(false);if(proc.head<0)proc.audition=selected+1;repaint();return;}
 else if(id<40){p.degree=id-30;p.color=0;}
 else if(id<60)p.color=id-40;
 else if(id<66)p.shape=id-60;
 else p.oct=jlimit(-1,1,p.oct+(id==66?-1:1));
 b.clips[selected].count=-1;commit();
 }
};
