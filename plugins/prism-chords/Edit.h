 int tab=0,top=70,grid=120,drag=0,pressed=-1,anchor=0,pasteAt=0;
 bool ghost=true;
 std::bitset<64> sel;
 Clip before,clipboard;Rect marquee;
 vector<Bank> undo,redo;
 int start(int n)const{int t=0;for(int i=0;i<n;i++)t+=spanOf(b,i);return t;}
 int total()const{return start(b.length);}
 int span()const{return spanOf(b,selected);}
 int px(int t)const{return 76+880*t/span();}
 int snapped(int t)const{return int(round(double(t)/grid))*grid;}
 int at(int x)const{return jlimit(0,span()-grid,snapped((x-76)*span()/880));}
 bool visible(int k)const{return k<=top&&k>top-24;}
 Rect noteRect(N n)const{return {px(n.t),334+(top-n.k)*13,max(4,px(n.t+n.len)-px(n.t)-1),12};}
 void focus(){
 sel.reset();pasteAt=0;auto c=material(b,selected);int lo=127,hi=0;
 for(int i=0;i<c.count;i++){lo=min(lo,c.notes[i].k);hi=max(hi,c.notes[i].k);}
 top=jlimit(23,127,(hi+lo)/2+12);
 }
 void remember(){undo.push_back(proc.get());if(undo.size()>80)undo.erase(undo.begin());redo.clear();}
 void history(bool back){
 auto& from=back?undo:redo;auto& to=back?redo:undo;if(from.empty())return;
 to.push_back(b);b=from.back();from.pop_back();selected=min(selected,b.length-1);title="Edited progression";focus();commit(false,false);
 }
 void apply(Clip c){
 if(!validClip(c,span())){status="Notes of the same pitch cannot overlap or extend past the slot.";repaint();return;}
 b.clips[selected]=c;commit(false);
 }
 void action(int id){
 auto c=material(b,selected);status="";
 if(id==70||id==71||id==72||id==84){tab=id==84?2:id-70;focus();repaint();return;}
 if(id==73||id==74){history(id==73);return;}
 if(id==80||id==81||id==82){
 int j=selected+(id==80?-1:1);if(j<0||j>7)return;
 if(id==82){if(b.length==8){status="All eight slots are in use.";repaint();return;}
 for(int i=b.length++;i>=j;i--){b.clips[i]=b.clips[i-1];b.pads[i]=b.pads[i-1];}}
 else{if(j>=b.length)return;swap(b.clips[j],b.clips[selected]);swap(b.pads[j],b.pads[selected]);}
 selected=j;focus();commit(false);return;
 }
 if(id==83){c.count=0;sel.reset();apply(c);return;}
 if(id>=85&&id<=89){Bank next=b;if(changeSpan(next,selected,id-85)){b=next;pasteAt=0;commit(false);}else{status="Timing too tight to shrink this slot.";repaint();}return;}
 if(id==90){b.clips[selected].count=-1;focus();commit();return;}
 if(id==92){grid=grid==120?60:grid==60?1:grid==1?480:grid==480?240:120;}
 if(id==95)ghost=!ghost;
 if(id==99){sel.reset();for(int i=0;i<c.count;i++)sel.set(i);}
 if(id==100||id==101)top=jlimit(23,127,top+(id==100?12:-12));
 if(id==96){clipboard.count=0;int first=span();for(int i=0;i<c.count;i++)if(sel.none()||sel[i]){clipboard.notes[clipboard.count++]=c.notes[i];first=min(first,c.notes[i].t);}
 for(int i=0;i<clipboard.count;i++)clipboard.notes[i].t-=first;
 status=String(clipboard.count)+" notes copied. Click the beat ruler to set the paste position.";}
 if(id==97&&clipboard.count>0){
 if(c.count+clipboard.count>64){status="64 notes per slot maximum.";repaint();return;}
 auto old=sel;sel.reset();for(int i=0;i<clipboard.count;i++){auto n=clipboard.notes[i];n.t+=pasteAt;sel.set(c.count);c.notes[c.count++]=n;}
 if(!validClip(c,span()))sel=old;apply(c);return;}
 if(id==98&&sel.any()){int h=0;for(int i=0;i<c.count;i++)if(!sel[i])c.notes[h++]=c.notes[i];c.count=h;sel.reset();apply(c);return;}
 if(id==93||id==94){
 if(id==93&&grid==1){status="Choose a grid before quantizing.";repaint();return;}
 auto& rng=juce::Random::getSystemRandom();
 for(int i=0;i<c.count;i++)if(sel.none()||sel[i]){
 auto& n=c.notes[i];
 if(id==93){n.t=min(span()-grid,snapped(n.t));n.len=min(n.len,span()-n.t);}
 else{n.v=jlimit(1,127,n.v+rng.nextInt(17)-8);n.t=jlimit(0,span()-n.len,n.t+rng.nextInt(25)-12);}
 }
 for(int i=0;i<c.count;i++)for(int j=0;j<c.count;j++)if(c.notes[i].k==c.notes[j].k&&c.notes[j].t>c.notes[i].t)c.notes[i].len=min(c.notes[i].len,c.notes[j].t-c.notes[i].t);
 apply(c);return;
 }
 repaint();
 }
 bool keyPressed(const KeyPress& key)override{
 int k=key.getKeyCode();auto mods=key.getModifiers();
 if(mods.isCommandDown()&&k=='Z'){history(!mods.isShiftDown());return true;}
 if(tab!=2)return false;
 if(k==KeyPress::backspaceKey||k==KeyPress::deleteKey){action(98);return true;}
 if(mods.isCommandDown()){if(k=='A')action(99);else if(k=='C')action(96);else if(k=='V')action(97);else return false;return true;}
 return false;
 }
 void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& wheel)override{
 if(tab==2&&wheel.deltaY!=0){top=jlimit(23,127,top+(wheel.deltaY>0?2:-2));repaint();}
 }
 void down(const MouseEvent& e){
 int x=e.x,y=e.y;before=material(b,selected);status="";
 if(x>=76&&x<956&&y>=303&&y<334){pasteAt=at(x);status="Paste position: beat "+String(1+pasteAt/480.,2);repaint();return;}
 if(x>=76&&x<956&&y>=650&&y<=700){
 int best=10;
 for(int i=0;i<before.count;i++){
 int pos=px(before.notes[i].t)+2;for(int h=0;h<i;h++)if(before.notes[i].t==before.notes[h].t)pos+=7;
 if(abs(x-pos)<best){best=abs(x-pos);anchor=i;}}
 if(best<10){if(!sel[anchor]){sel.reset();sel.set(anchor);}drag=3;mouseDrag(e);}return;}
 if(y<334||y>=646||x<24||x>=956)return;
 int k=top-(y-334)/13;
 if(x<76){proc.audition=100+k;return;}
 for(int i=before.count-1;i>=0;i--){
 auto r=noteRect(before.notes[i]);if(!r.contains(x,y))continue;
 if(e.mods.isPopupMenu()){sel.reset();sel.set(i);action(98);return;}
 if(e.mods.isShiftDown()){sel.flip(i);repaint();if(!sel[i])return;}
 else if(!sel[i]){sel.reset();sel.set(i);}
 drag=x>=r.getRight()-min(8,r.getWidth()/2)?2:1;anchor=i;repaint();return;
 }
 sel.reset();if(e.mods.isPopupMenu()){repaint();return;}
 if(e.mods.isShiftDown()){drag=4;marquee={x,y,0,0};return;}
 if(before.count==64){status="64 notes per slot maximum.";repaint();return;}
 int t=at(x);anchor=before.count++;before.notes[anchor]={k,t,min(span()-t,grid==1?120:grid),96};
 if(!validClip(before,span())){status="No room at this grid position.";repaint();return;}
 sel.set(anchor);drag=5;b.clips[selected]=before;repaint();
 }
 void mouseDrag(const MouseEvent& e)override{
 if(pressed==91&&e.getDistanceFromDragStart()>4){
 pressed=-1;auto f=File::getSpecialLocation(File::tempDirectory).getNonexistentChildFile("Prism Chords",".mid");
 if(!writeMidi(f,b)||!DragAndDropContainer::performExternalDragDropOfFiles({f.getFullPathName()},false,this)){status="Drag unavailable. Use Export MIDI.";repaint();}return;}
 if(!drag)return;
 if(drag==4){marquee=Rect(e.getMouseDownPosition(),e.getPosition());sel.reset();for(int i=0;i<before.count;i++)if(visible(before.notes[i].k)&&marquee.intersects(noteRect(before.notes[i])))sel.set(i);repaint();return;}
 auto c=before;int dx=snapped(e.getDistanceFromDragStartX()*span()/880),dy=round(-e.getDistanceFromDragStartY()/13.);
 for(int i=0;i<c.count;i++)if(sel[i]){
 auto& n=c.notes[i];
 if(drag==1){n.k+=dy;n.t+=dx;}
 if(drag==2)n.len=jlimit(1,span()-n.t,n.len+dx);
 if(drag==3)n.v=jlimit(1,127,(700-e.y)*127/48);
 if(drag==5)n.len=jlimit(grid,span()-n.t,snapped((e.x-76)*span()/880)-n.t);
 }
 if(validClip(c,span()))b.clips[selected]=c;
 repaint();
 }
 void mouseUp(const MouseEvent& e)override{
 int dest=hit(e.getPosition());
 if(tab==1&&pressed>=20&&pressed<28&&dest>=20&&dest<28&&dest!=pressed){
 int j=dest-20;swap(b.pads[selected],b.pads[j]);swap(b.clips[selected],b.clips[j]);selected=j;b.length=max(b.length,j+1);commit(false);}
 if(drag&&drag!=4){
 if(drag==5||e.getDistanceFromDragStart()>0||drag==3)commit(false);
 if(drag!=3&&proc.head<0)proc.audition=100+material(b,selected).notes[anchor].k;
 }
 drag=0;pressed=-1;repaint();
 }
