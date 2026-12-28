#include "Prism.cpp"
#include <iostream>
#define CHECK(x) if(!(x)){std::cerr<<"Failure at "<<__LINE__<<std::endl;return 1;}
int main(){
 ScopedJuceInitialiser_GUI gui;
 Prism p;p.prepareToPlay(48000,512);
 AudioBuffer<float> audio(2,512);MidiBuffer m;
 m.addEvent(MidiMessage::noteOn(1,36,(uint8)100),50);p.processBlock(audio,m);
 CHECK(m.getNumEvents()==5&&audio.getMagnitude(0,512)>0&&(*m.begin()).samplePosition==50);
 m.clear();m.addEvent(MidiMessage::noteOff(1,36),60);p.processBlock(audio,m);CHECK(m.getNumEvents()==5);
 Bank b;int cases=0;
 for(int k=0;k<12;k++)for(int mode=0;mode<8;mode++)for(int d=0;d<7;d++)for(int c=0;c<16;c++)for(int s=0;s<6;s++)for(int o=-1;o<=1;o++){
 b.key=k;b.mode=mode;Pad pad{d,c,s,o};auto a=chord(b,pad);CHECK(a.n>=3&&a.v[0]>=0&&a.v[a.n-1]<=127&&!label(b,pad).empty());cases++;
 }
 b.key=0;
 for(int i=0;i<28;i++){
 preset(b,i);auto sm=b;smooth(sm);for(int h=0;h<b.length;h++){CHECK(label(sm,sm.pads[h])==label(b,b.pads[h]));}
 auto folder=File::getCurrentWorkingDirectory().getChildFile("MIDI");folder.createDirectory();
 CHECK(writeMidi(folder.getChildFile(String(library[i].title).replace("  /  "," - ")+".mid"),b));
 p.put(b);MemoryBlock mb;p.getStateInformation(mb);p.put({});p.setStateInformation(mb.getData(),int(mb.getSize()));CHECK(encode(p.get()).isEquivalentTo(encode(b)));
 auto file=File::getCurrentWorkingDirectory().getChildFile("test.mid");CHECK(writeMidi(file,b));FileInputStream in(file);MidiFile mf;CHECK(mf.readFrom(in)&&mf.getNumTracks()==1&&mf.getLastTimestamp()==480*b.beats*b.length);
 p.command=1;m.clear();p.processBlock(audio,m);CHECK(!m.isEmpty());p.command=-1;m.clear();p.processBlock(audio,m);CHECK(!m.isEmpty());
 }
 preset(b,0);p.put(b);View v(p);auto img=v.createComponentSnapshot(v.getLocalBounds());FileOutputStream f(File::getCurrentWorkingDirectory().getChildFile("preview.png"));f.setPosition(0);f.truncate();PNGImageFormat png;CHECK(png.writeImageToStream(img,f));
#include "Gesture.h"
 p.command=1;
 File wav=File::getCurrentWorkingDirectory().getChildFile("demo.raw");FileOutputStream os(wav);os.setPosition(0);os.truncate();
 for(int block=0;block<504;block++){
 if(block==450)p.command=-1;
 m.clear();p.processBlock(audio,m);
 for(int z=0;z<512;z++)os.writeShort((short)(audio.getSample(0,z)*30000));
 }
 std::cout<<cases<<" voicings and all presets passed"<<std::endl;
}
