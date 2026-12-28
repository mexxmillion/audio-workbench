 if(tab==1){
 heading("ARRANGEMENT    /    "+String(total()/480)+" BEATS",24,276);
 box(80,{379,273,90,30},"Earlier");box(81,{477,273,90,30},"Later");box(82,{575,273,107,30},"Duplicate");box(83,{690,273,108,30},"Clear slot");
 box(84,{806,273,150,30},"Edit notes");
 int x=24;int low=127,hi=0;
 for(int j=0;j<b.length;j++){auto c=material(b,j);for(int h=0;h<c.count;h++){low=min(low,c.notes[h].k);hi=max(hi,c.notes[h].k);}}
 int range=max(24,hi-low+5);low=(hi+low-range)/2;
 for(int j=0;j<b.length;j++){
 int w=932*(start(j+1))/total()+24-x;
 Rect area(x,318,w-2,264);hits.push_back({area,20+j});g.setColour(j==selected?panel.brighter(.12f):panel);g.fillRoundedRectangle(area.toFloat(),6);
 txt(identify(b,j),{x+6,324,w-12,25},17,j==selected?mint:ink,true);
 for(int t=480;t<spanOf(b,j);t+=480){g.setColour(dark);g.drawVerticalLine(x+w*t/spanOf(b,j),352,549);}
 auto c=material(b,j);
 for(int k=0;k<c.count;k++){auto n=c.notes[k];g.setColour(j==selected?mint:purple);g.fillRoundedRectangle(float(x+2+(w-4)*n.t/spanOf(b,j)),float(547-(n.k-low)*184/range),float(max(2,(w-4)*n.len/spanOf(b,j)-2)),float(max(2,155/range)),1);}
 txt(String(spanOf(b,j)/480)+" beat"+(spanOf(b,j)==480?"":"s"),{x+6,551,w-10,22},13,muted);x+=w;
 }
 if(proc.head>=0){g.setColour(ink);g.drawVerticalLine(24+932*proc.head/total(),318,582);}
 heading("SLOT "+String(selected+1)+"    /    DURATION",24,605);
 for(int i=0;i<5;i++)box(85+i,{24+i*112,634,105,36},i?String(i)+(i==1?" beat":" beats"):"Default",b.clips[selected].beats==i,purple);
 box(90,{612,634,157,36},"Restore chord");box(91,{777,634,179,36},"Drag MIDI to DAW",true);
 txt(status.isEmpty()?"Select a slot to change its length. Drag one slot onto another to swap them.":status,{24,690,932,30},16,muted);
 }else{
 auto c=material(b,selected);int span=spanOf(b,selected);
 box(92,{24,272,105,30},grid==1?"Snap off":"Grid 1/"+String(1920/grid));
 box(93,{136,272,95,30},"Quantize");box(94,{238,272,98,30},"Humanize");
 box(95,{343,272,72,30},"Ghost",ghost,purple);
 box(96,{422,272,59,30},"Copy");box(97,{488,272,62,30},"Paste");box(98,{557,272,69,30},"Delete");
 box(99,{633,272,61,30},"All");box(90,{701,272,72,30},"Reset");
 box(91,{780,272,176,30},"Drag MIDI to DAW",true);
 box(100,{24,309,47,23},"Up",false,mint,12);
 for(int t=0;t<span;t+=480)txt("Beat "+String(1+t/480),{px(t)+4,307,98,23},13,muted,true);
 for(int r=0;r<24;r++){
 int k=top-r,y=334+13*r;bool in=false;for(int d:scales[b.mode])if((k+120-b.key)%12==d)in=true;
 bool black=String(keys[k%12]).containsChar('b')||k%12==6;
 g.setColour(in?Colour(0xff232c3c):Colour(0xff181c29));g.fillRect(76,y,880,12);
 g.setColour(black?panel:Colour(0xffdae1ed));g.fillRect(24,y,48,12);
 txt(MidiMessage::getMidiNoteName(k,false,true,4),{24,y,47,12},11,black?ink:dark,true,Justification::centred);
 }
 for(int t=0;t<span;t+=grid==1?120:grid){g.setColour(ink.withAlpha(t%480?.09f:.32f));g.drawVerticalLine(px(t),334,646);}
 if(pasteAt>0&&pasteAt<span){g.setColour(purple);g.drawVerticalLine(px(pasteAt),307,646);}
 if(ghost){
 auto ref=material(b,selected,true);
 for(int i=0;i<ref.count;i++){auto n=ref.notes[i];if(visible(n.k)){g.setColour(muted.withAlpha(.42f));g.fillRoundedRectangle(noteRect(n).toFloat(),3);}}
 }
 for(int i=0;i<c.count;i++){
 auto n=c.notes[i];if(!visible(n.k))continue;
 auto r=noteRect(n);g.setColour(sel[i]?purple:mint.withAlpha(.48f+n.v*.004f));g.fillRoundedRectangle(r.toFloat(),3);
 if(r.getWidth()>43)txt(MidiMessage::getMidiNoteName(n.k,false,true,4)+"   "+String(n.v),r.reduced(5,0),11,dark,true);
 if(r.getWidth()>14){g.setColour(dark.withAlpha(.5f));g.drawVerticalLine(r.getRight()-5,r.getY()+3,r.getBottom()-3);}
 }
 box(101,{24,648,47,23},"Down",false,mint,12);
 txt("VEL",{24,677,50,22},12,muted,true);
 g.setColour(panel);g.fillRect(76,650,880,50);
 for(int i=0;i<c.count;i++){
 int count=0,idx=0;for(int h=0;h<c.count;h++)if(c.notes[h].t==c.notes[i].t){count++;if(h<i)idx++;}
 auto n=c.notes[i];int x=px(n.t)+idx*7;g.setColour(sel[i]?purple:mint);g.fillRect(x,699-n.v*47/127,5,1+n.v*47/127);
 }
 if(proc.head>=0&&last==selected){g.setColour(ink);g.drawVerticalLine(px(jlimit(0,span,int(proc.head)-start(selected))),331,700);}
 if(drag==4){g.setColour(purple.withAlpha(.2f));g.fillRect(marquee);g.setColour(purple);g.drawRect(marquee);}
 txt(status.isEmpty()?"Click to draw   /   Drag edge to resize   /   Shift-select   /   Right-click to erase   /   Scroll for pitch":status,{24,708,925,25},15,muted);
 }
 return;
