 auto screen=[&](String name){
 auto shot=v.createComponentSnapshot(v.getLocalBounds());FileOutputStream stream(File::getCurrentWorkingDirectory().getChildFile(name+".png"));stream.setPosition(0);stream.truncate();return png.writeImageToStream(shot,stream);
 };
 v.action(71);CHECK(screen("Arrange"));
 v.action(72);CHECK(screen("Piano"));
 auto gesture=[&](int x,int y,int x2,int y2,int mods=0){
 auto make=[&](int u,int w){return MouseEvent(Desktop::getInstance().getMainMouseSource(),Point<float>(u,w),ModifierKeys(mods|ModifierKeys::leftButtonModifier),1,0,0,0,0,&v,&v,Time::getCurrentTime(),Point<float>(x,y),Time::getCurrentTime(),1,u!=x||w!=y);};
 v.mouseDown(make(x,y));if(x!=x2||y!=y2)v.mouseDrag(make(x2,y2));v.mouseUp(make(x2,y2));
 };
 int y=334+(v.top-65)*13+5;
 gesture(187,y,405,y);CHECK(v.b.clips[0].count==6&&v.b.clips[0].notes[5].len==240);
 gesture(198,y,308,y-13);CHECK(v.b.clips[0].notes[5].t==240&&v.b.clips[0].notes[5].k==66);
 gesture(511,y-13,621,y-13);CHECK(v.b.clips[0].notes[5].len==360);
 gesture(298,690,298,660);CHECK(v.b.clips[0].notes[5].v==105);
 v.action(96);v.pasteAt=600;v.action(97);CHECK(v.b.clips[0].count==7);
 v.action(98);CHECK(v.b.clips[0].count==6);v.history(true);CHECK(v.b.clips[0].count==7);v.history(false);CHECK(v.b.clips[0].count==6);
 v.action(88);CHECK(v.span()==1440&&v.b.clips[0].notes[5].t==360);
 v.action(94);v.action(93);CHECK(v.b.clips[0].notes[5].t%120==0);
 v.action(82);CHECK(v.b.length==5&&v.span()==1440);
 CHECK(screen("Edited"));
 MemoryBlock edits;p.getStateInformation(edits);p.put({});p.setStateInformation(edits.getData(),int(edits.getSize()));CHECK(encode(v.b).isEquivalentTo(encode(p.get())));
 auto legacy=encode(b);legacy.removeAllChildren(nullptr);Bank old;CHECK(decode(legacy,old)&&old.clips[0].count==-1);
 Bank test;test.length=1;test.clips[0].count=3;test.clips[0].notes[0]={60,0,120,84};test.clips[0].notes[1]={64,0,240,90};test.clips[0].notes[2]={67,0,480,125};
 CHECK(identify(test,0)=="C");test.clips[0].notes[1].k=63;CHECK(identify(test,0)=="Cm");
 test.clips[0].notes[2].t=20;p.put(test);p.audition=0;p.command=1;int events=0;
 for(int block=0;block<62;block++){m.clear();p.processBlock(audio,m);for(auto event:m){auto msg=event.getMessage();if(msg.getNoteNumber()==67&&msg.isNoteOn()){CHECK(abs(event.samplePosition+block*512-1200)<=1&&msg.getVelocity()==125);}events++;}}
 CHECK(events==6);
 auto customFile=File::getCurrentWorkingDirectory().getChildFile("edited.mid");CHECK(writeMidi(customFile,test));FileInputStream customIn(customFile);MidiFile readBack;CHECK(readBack.readFrom(customIn));bool found=false;
 for(auto h:*readBack.getTrack(0))if(h->message.isNoteOn()&&h->message.getNoteNumber()==67){found=true;CHECK(h->message.getTimeStamp()==20&&h->message.getVelocity()==125);}
 CHECK(found);p.put(b);std::cout<<"Piano roll gestures, undo/redo, custom playback, export and recall passed"<<std::endl;
 Bank song=b;song.beats=4;song.tempo=88;
 for(int j=0;j<song.length;j++){
 auto& c=song.clips[j];auto a=chord(song,song.pads[j]);c.count=0;
 for(int h=0;h<a.n;h++)c.notes[c.count++]={a.v[h],h*18, h==0?1740:800-h*24,104-h*7};
 for(int h=0;h<4;h++)c.notes[c.count++]={a.v[1+h%(a.n-1)],960+h*240,212,90-h*6};
 c.notes[c.count++]={a.v[a.n-1],960,650,72};
 if(!validClip(c,1920))--c.count;
 CHECK(validClip(c,1920));
 }
 v.b=song;v.selected=0;v.focus();CHECK(screen("RollExample"));
 auto path=File::getCurrentWorkingDirectory();MemoryOutputStream data;encode(song).writeToStream(data);
 CHECK(path.getChildFile("Glass.prism").replaceWithData(data.getData(),data.getDataSize()));
 CHECK(writeMidi(path.getChildFile("Glass.mid"),song));
