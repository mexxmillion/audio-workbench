#include "Plugin.cpp"
#define CHECK(x) if(!(x)){fprintf(stderr,"Failed line %d %s\n",__LINE__,#x);return 1;}
int main(){
 ScopedJuceInitialiser_GUI init;
 Instrument synth;synth.prepareToPlay(48000,512);Editor ed(synth);
 bool seen[Count]{};
 auto snap=[&](String file){
 auto image=ed.createComponentSnapshot(ed.getLocalBounds());
 FileOutputStream output(File::getCurrentWorkingDirectory().getChildFile(file));output.setPosition(0);output.truncate();PNGImageFormat().writeImageToStream(image,output);};
 for(int j=0;j<7;j++){
 ed.tabs[j].onClick();snap("Panel"+String(j)+".png");
 for(int i=0;i<Count;i++){auto& c=ed.controls[i];seen[i]|=c.button.isVisible()||c.knob.isVisible()||c.choice.isVisible();}
 }
 for(int b=0;b<=3;b++){
 ed.change(Bank,b);ed.change(Mixer,b?b-1:3);ed.change(Model,b?b-1:3);
 for(int j=0;j<2;j++){ed.change(StyleA+j,b?b-1:0);ed.change(Type1+j,b?b-1:0);}
 for(int page=0;page<3;page++){
 ed.tabs[page].onClick();
 if(page==2&&b==2)snap("Stepped.png");if(!page)snap("Module"+String(b)+".png");
 for(int i=0;i<Count;i++){auto& c=ed.controls[i];seen[i]|=c.button.isVisible()||c.knob.isVisible()||c.choice.isVisible();}
 }}
 ed.use(0);
 ed.tabs[0].onClick();auto& attack=ed.controls[A].knob;
 attack.onDragStart();attack.setValue(.1234,sendNotificationSync);
 CHECK(ed.bubble.isVisible()&&ed.bubble.amount=="123.4 ms");
 snap("Popup.png");attack.onDragEnd();CHECK(ed.bubble.isVisible());
 ed.hideAt=0;ed.timerCallback();CHECK(!ed.bubble.isVisible());
 CHECK(formatted(FS,.725f)=="72.5%"&&formatted(FR,1.75f)=="1.8 s");
 ed.tabs[6].onClick();ed.change(VelocityMap+1,.375);ed.change(KeyMap+8,-.4);
 MemoryBlock maps;synth.getStateInformation(maps);ed.use(9);
 CHECK(ed.value(VelocityMap+1)==0);synth.setStateInformation(maps.getData(),int(maps.getSize()));
 CHECK(std::abs(ed.value(KeyMap+8)+.4)<.001&&ed.value(VelocityMap+1)==.375f);
 ed.use(10);ed.tabs[0].onClick();snap("Hybrid.png");
 CHECK(ed.value(Bank)==1&&ed.value(Mixer)==1&&ed.value(Model)==2);
 ed.controls[Bank].choice.setSelectedId(3,sendNotificationSync);ed.timerCallback();
 CHECK(ed.value(Bank)==2&&ed.value(Mixer)==1&&ed.value(Model)==2);
 ed.use(0);
 for(int i=0;i<Count;i++){if(!seen[i])fprintf(stderr,"Missing %s\n",specs[i].name);CHECK(seen[i]);}
 ed.controls[Cut].knob.setValue(567,sendNotificationSync);
 CHECK(std::abs(ed.value(Cut)-567)<.1);
 ed.init.onClick();ed.init.onClick();snap("Init.png");
 CHECK(ed.value(OnA)&&!ed.value(OnB)&&!ed.value(OnC)&&ed.value(Bypass)&&!ed.value(OnArp));
 for(int i=OnA;i<=OnMaster;i++){
 auto& btn=ed.controls[i].button;bool before=ed.enabled(i);
 btn.onClick();CHECK(before!=ed.enabled(i));btn.onClick();CHECK(before==ed.enabled(i));}
 ed.undo.onClick();CHECK(std::abs(ed.value(Cut)-567)<.1);
 MemoryBlock b;synth.load(3);synth.getStateInformation(b);synth.load(0);synth.setStateInformation(b.getData(),int(b.getSize()));
 CHECK(synth.patch==3&&ed.value(Arp)==3);
 auto xml=AudioProcessor::getXmlFromBinary(b.getData(),int(b.getSize()));auto tree=ValueTree::fromXml(*xml);
 for(int i=OnA;i<Count;i++)tree.removeChild(tree.getChildWithProperty("id",idFor(i)),nullptr);
 MemoryBlock old;AudioProcessor::copyXmlToBinary(*tree.createXml(),old);ed.init.onClick();synth.setStateInformation(old.getData(),int(old.getSize()));
 CHECK(ed.enabled(OnB)&&ed.enabled(OnArp)&&ed.value(Arp)==3&&ed.value(TuneA)==0);
 AudioBuffer<float> buf(2,512);MidiBuffer mb;mb.addEvent(MidiMessage::noteOn(1,55,.8f),0);
 float peak=0;for(int j=0;j<100;j++){synth.processBlock(buf,mb);peak=std::max(peak,buf.getMagnitude(0,512));}
 CHECK(peak>.001);
 for(int i:{OnA,OnB,OnC,OnSub,OnNoise}){
 Engine e;e.target=preset(9);e.target[OnA]=0;e.target[i]=1;e.prepare(48000);e.note(60,.8);float o[2],max=0;
 for(int t=0;t<5000;t++){e.render(o);max=std::max(max,std::abs(o[0]));}
 CHECK(max>.001);e.target[i]=0;for(int t=0;t<20000;t++)e.render(o);CHECK(std::abs(o[0])<.0001);}
 fprintf(stderr,"Verified controls, Init, undo, power, migration, audio. MIDI peak %.4f\n",peak);
}
