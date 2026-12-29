#include "Flux.cpp"
int main(){
 ScopedJuceInitialiser_GUI gui;
 Pulse p; MidiBuffer m; if(p.v(Mix)!=100)return 6;
 for(int rate:{44100,48000,96000})for(int k=0;k<patches.size();k++){
 p.load(k);if(p.v(Mix)!=100)return 7;p.prepareToPlay(rate,257);
 MemoryBlock state,copy;p.getStateInformation(state);p.set(X,0);p.setStateInformation(state.getData(),state.getSize());p.getStateInformation(copy);if(copy!=state)return 1;
 AudioBuffer<float> b(2,257);
 float pk=0,diff=0;
 for(int j=0;j<400;j++){
 for(int i=0;i<257;i++)for(int c=0;c<2;c++)b.setSample(c,i,.2*sin((i+257*j)*.05)+.07*sin(i*.8));
 auto orig=b;p.processBlock(b,m);
 for(int i=0;i<257;i++)for(int c=0;c<2;c++){float y=b.getSample(c,i);if(!isfinite(y))return 2;pk=max(pk,abs(y));diff+=abs(y-orig.getSample(c,i));}}
 cout<<rate<<" "<<k<<" "<<pk<<" "<<diff<<endl;
 if(pk<.001||pk>2||(k==6?diff>.01:diff<10))return 3;
 }
 for(int k=0;k<7;k++){p.load(0);p.set(Mode,k);p.set(Res,100);p.set(Drive,90);p.prepareToPlay(44100,257);AudioBuffer<float> z(2,257);for(int j=0;j<300;j++){p.set(Cut,j%2?100:0);for(int c=0;c<2;c++)for(int i=0;i<257;i++)z.setSample(c,i,sin(i*1.7));p.processBlock(z,m);for(int i=0;i<257;i++)if(!isfinite(z.getSample(0,i))||abs(z.getSample(0,i))>10)return 4;}}
 p.load(0);Panel ed(p);
 auto check=[&](bool ok,int line){if(!ok){cerr<<"failed "<<line<<endl;exit(5);}};
 #define VERIFY(x) check((x),__LINE__)
 {
 TemporaryFile tmp(".pulsefold");
 auto file=tmp.getFile();
 p.load(3);p.set(Mix,37);p.set(Base+Steps+5,21);p.set(Second,12);p.set(PD,0);p.set(Timing+11,47);
 VERIFY(p.saveSound(file));
 MemoryBlock saved;p.getStateInformation(saved);
 p.load(0);VERIFY(p.title().isEmpty());VERIFY(p.loadSound(file));
 MemoryBlock restored;p.getStateInformation(restored);VERIFY(saved==restored);
 p.load(4);p.setStateInformation(saved.getData(),saved.getSize());
 VERIFY(p.title()==file.getFileNameWithoutExtension()&&p.v(Mix)==37&&p.v(Second)==12&&!p.v(PD));
 VERIFY(p.v(Base+Steps+5)==21&&p.v(Timing+11)==47);
 p.set(Mix,84);VERIFY(p.saveSound(file));p.load(0);VERIFY(p.loadSound(file)&&p.v(Mix)==84);
 MemoryBlock damaged;VERIFY(file.loadFileAsData(damaged));
 memset(static_cast<char*>(damaged.getData())+damaged.getSize()-4,255,4);
 VERIFY(file.replaceWithData(damaged.getData(),damaged.getSize()));
 p.load(1);VERIFY(!p.loadSound(file)&&p.v(Mix)==100&&p.preset==1);
 VERIFY(file.replaceWithText("invalid"));VERIFY(!p.loadSound(file));
 p.load(0);
 }
 auto drag=[&](int tool,int a,int b,bool right=false){
 ed.tool=tool;ed.active=540;ed.previous=-1;ed.saveEdit();
 ed.stroke(58+58.75*a,643,right);ed.stroke(58+58.75*b,495,right);};
 auto initial=ed.snapshot();
 drag(0,0,15);VERIFY(abs(p.v(Base+Steps+6)-40)<.001);
 ed.history(false);VERIFY(initial==ed.snapshot());ed.history(true);
 drag(1,15,0);VERIFY(abs(p.v(Base+Steps+6)-60)<.001);
 drag(2,2,7);VERIFY(p.v(Base+Ties+2)&&p.v(Base+Ties+6)&&!p.v(Base+Ties+7));
 drag(2,4,6,true);VERIFY(!p.v(Base+Ties+4)&&p.v(Base+Ties+6));
 p.set(Extra,1);drag(3,1,7);VERIFY(p.v(Base+Steps+5)==50);
 MemoryBlock old;{MemoryOutputStream legacy(old,false);legacy.writeInt(0);for(int i=0;i<Power;i++)legacy.writeFloat(p.options[i].size()==destinations?p.v(i)/9.f:p.p[i]->convertTo0to1(p.v(i)));}
 p.set(PF,0);p.setStateInformation(old.getData(),old.getSize());VERIFY(p.v(PF)&&p.v(MapY)==6&&p.v(Base+Stride*2)==3);
 p.setStateInformation(old.getData(),4*(Extra+1));VERIFY(!p.v(Extra)&&p.v(Extra+6));
 float a[Stride]{};a[Length]=3;a[Steps]=100;a[Ties]=1;a[A]=100;
 VERIFY(Pulse::contour(a,0,.5,false,0,false)==.25f);
 VERIFY(Pulse::contour(a,1,.5,false,2,false)==1);
 VERIFY(Pulse::contour(a,1,0,false,1,false)==.5);
 VERIFY(Pulse::contour(a,1,.5,true,2,true)==-1);
 for(int dir=0;dir<3;dir++)for(int style=0;style<3;style++){
 p.set(Extra+1,style);p.set(Extra+2,dir);p.prepareToPlay(44100,257);
 AudioBuffer<float> audio(2,257);audio.clear();p.processBlock(audio,m);VERIFY(p.head[0]==(dir==1?15:0));
 MemoryBlock state;p.getStateInformation(state);p.load(0);p.setStateInformation(state.getData(),state.getSize());VERIFY(p.v(Extra+1)==style&&p.v(Extra+2)==dir);}
 ed.selectPreset(0);
 for(int n=1;n<=16;n++){
 p.set(Base+Length,n);
 for(int k=1;k<40+n;k++){
 if(k==8||k==9||k==18||k==19||k==38||k==39)continue;
 auto before=ed.snapshot();ed.apply(k);int hits=0;
 for(int j=0;j<n;j++){float value=p.v(Base+Steps+j);VERIFY(value>=0&&value<=100);hits+=value>50;}
 if(k>=40)VERIFY(hits==k-39);
 ed.history(false);VERIFY(before==ed.snapshot());
 }}
 ed.apply(35);VERIFY(p.v(Chance+1)==55);ed.apply(70);ed.lane=1;ed.apply(71);VERIFY(p.v(Chance+17)==55&&p.v(Base+Stride)==2);
 ed.lane=0;ed.page=1;drag(1,0,15);VERIFY(p.v(Chance)==0&&p.v(Chance+15)==100);ed.apply(72);VERIFY(p.v(Chance)==100);
 ed.page=0;
 ed.selectPreset(0);ed.tool=0;ed.active=-1;
 for(int i=0;i<2;i++){ed.lane=i?2:0;if(!i)drag(2,1,4);else drag(2,7,9);
 auto img=ed.createComponentSnapshot(ed.getLocalBounds());FileOutputStream os(File::getCurrentWorkingDirectory().getChildFile(i?"Bipolar.png":"Draw.png"));os.setPosition(0);os.truncate();PNGImageFormat().writeImageToStream(img,os);}
 for(int page=0;page<6;page++){
 ed.page=page;auto first=ed.snapshot();ed.dice(false);VERIFY(first!=ed.snapshot());ed.history(false);VERIFY(first==ed.snapshot());
 drag(1,0,15);VERIFY(p.v(ed.editBase())==0&&p.v(ed.editBase()+15)==100);ed.dice(true);}
 ed.apply(70);ed.lane=1;ed.apply(71);VERIFY(ed.snapshot()==ed.copied);
 p.prepareToPlay(48000,257);AudioBuffer<float> audio(2,257);
 for(int j=0;j<900;j++){audio.clear();audio.setSample(0,0,.4);p.processBlock(audio,m);VERIFY(isfinite(audio.getSample(0,100)));}
 ed.page=0;ed.stacked=true;ed.tool=0;
 auto img=ed.createComponentSnapshot(ed.getLocalBounds());FileOutputStream os(File::getCurrentWorkingDirectory().getChildFile("Stack.png"));os.setPosition(0);os.truncate();PNGImageFormat().writeImageToStream(img,os);
 p.load(0);ed.lane=0;ed.stacked=false;ed.matrix=true;
 p.set(Second,6);p.set(DepthB,36);p.set(Second+1,10);p.set(DepthB+1,-22);p.set(StepOn+2,0);
 auto mat=ed.createComponentSnapshot(ed.getLocalBounds());FileOutputStream mx(File::getCurrentWorkingDirectory().getChildFile("Matrix.png"));mx.setPosition(0);mx.truncate();PNGImageFormat().writeImageToStream(mat,mx);
 for(auto* q:p.getParameters())VERIFY(q->isAutomatable());
 VERIFY(p.getParameters().size()==Total);
 auto run=[&](){
 p.prepareToPlay(44100,256);AudioBuffer<float> b(2,256);float diff=0;
 for(int j=0;j<180;j++){for(int i=0;i<256;i++)for(int c=0;c<2;c++)b.setSample(c,i,.25f*sinf(.13f*i));auto orig=b;p.processBlock(b,m);for(int i=0;i<256;i++){VERIFY(isfinite(b.getSample(0,i)));diff+=abs(b.getSample(0,i)-orig.getSample(0,i));}}return diff;};
 p.set(PM,0);VERIFY(run()<.01);
 p.set(PM,1);p.set(Output,0);for(int i=Power;i<PM;i++)p.set(i,0);VERIFY(run()<.01);
 for(int id:{int(PF),int(PA),int(PD),int(PC),int(PG),int(PP),int(PL),int(PR)}){
 p.set(StepOn+2,1);p.set(id,1);VERIFY(run()>1);p.set(id,0);}
 p.set(PG,1);p.set(StepOn+1,0);VERIFY(run()<.01&&p.v(Base+Stride)==2);
 p.load(6);p.set(Second,6);p.set(DepthB,90);VERIFY(run()>1);
 p.set(StepOn,0);VERIFY(run()<.01&&p.v(Second)==6);
 cout<<Total<<" automatable params"<<endl;
 cout<<"PASS"<<endl;
}
