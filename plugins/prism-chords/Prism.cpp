#include <juce_audio_processors/juce_audio_processors.h>
#include "Harmony.h"
using namespace juce;
#include "Roll.h"
constexpr bool fx=JucePlugin_IsMidiEffect;
static ValueTree encode(const Bank& b){
 ValueTree v("Prism1");for(auto x:{b.key,b.mode,b.length,b.tempo,b.beats,b.tone,b.pattern})v.setProperty("x"+String(v.getNumProperties()),x,nullptr);
 for(auto p:b.pads)for(int x:{p.degree,p.color,p.shape,p.oct})v.setProperty("x"+String(v.getNumProperties()),x,nullptr);
 for(auto& c:b.clips){
 ValueTree slot("clip");slot.setProperty("beats",c.beats,nullptr);slot.setProperty("size",c.count,nullptr);
 for(int i=0;i<c.count;i++){auto n=c.notes[i];ValueTree note("note");note.setProperty("pitch",n.k,nullptr);note.setProperty("time",n.t,nullptr);note.setProperty("length",n.len,nullptr);note.setProperty("velocity",n.v,nullptr);slot.addChild(note,-1,nullptr);}
 v.addChild(slot,-1,nullptr);}
 return v;
}
static bool decode(ValueTree v,Bank& b){
 if(!v.hasType("Prism1"))return false;
 int i=0;bool valid=true;
 auto read=[&](int hi,int lo=0){int x=v.getProperty("x"+String(i++),-99);if(x<lo||x>hi)valid=false;return x;};
 Bank a;a.key=read(11);a.mode=read(7);a.length=read(8,1);a.tempo=read(240,40);a.beats=read(4,1);a.tone=read(3);a.pattern=read(3);
 for(auto& p:a.pads)p={read(6),read(15),read(5),read(1,-1)};
 if(!valid)return false;
 if(v.getNumChildren()!=0&&v.getNumChildren()!=8)return false;
 for(int j=0;j<v.getNumChildren();j++){
 auto t=v.getChild(j);auto& c=a.clips[j];c.beats=t.getProperty("beats",-1);c.count=t.getProperty("size",-2);
 if(c.beats<0||c.beats>4||c.count< -1||c.count>64||t.getNumChildren()!=max(0,c.count))return false;
 for(int h=0;h<c.count;h++){auto r=t.getChild(h);c.notes[h]={int(r["pitch"]),int(r["time"]),int(r["length"]),int(r["velocity"])};}
 if(!validClip(c,spanOf(a,j)))return false;}
 b=a;return valid;
}
struct Prism:AudioProcessor{
 Score score,prepared;bool dirty=true;double cursor=0;int edge=0;atomic<int> head{-1};SpinLock lock;Bank bank,live;atomic<int> command{0},playing{-1},audition{0},revision{0};
 MidiBuffer out;Notes on;int source=-1,channel=1;double gate=0,sr=44100;int transport=0;bool running=false;
 struct Voice{double phase=0,delta=0;float amp=0,vel=0,env=0;bool held=false;} voices[128];
 Prism():AudioProcessor(fx?BusesProperties():BusesProperties().withOutput("Stereo",AudioChannelSet::stereo(),true)){preset(bank,0);prepared.build(bank);score=prepared;live=bank;}
 Bank get(){SpinLock::ScopedLockType l(lock);return bank;}
 void put(const Bank& b){Score next;next.build(b);SpinLock::ScopedLockType l(lock);bank=b;prepared=next;dirty=true;}
 const String getName()const override{return JucePlugin_Name;}
 bool acceptsMidi()const override{return true;}
 bool producesMidi()const override{return true;}
 bool isMidiEffect()const override{return fx;}
 bool isBusesLayoutSupported(const BusesLayout& l)const override{return fx?l.outputBuses.isEmpty():l.getMainOutputChannelSet()==AudioChannelSet::stereo();}
 double getTailLengthSeconds()const override{return fx?0:1;}
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}const String getProgramName(int)override{return "Prism";}
 void changeProgramName(int,const String&)override{}
 bool hasEditor()const override{return true;}AudioProcessorEditor* createEditor()override;
 void getStateInformation(MemoryBlock& m)override{MemoryOutputStream s(m,false);encode(get()).writeToStream(s);}
 void setStateInformation(const void* d,int n)override{Bank b;if(decode(ValueTree::readFromData(d,n),b)){put(b);revision++;command=-1;}}
 void prepareToPlay(double rate,int)override{sr=rate;head=-1;out.ensureSize(65536);running=false;playing=-1;source=-1;on={};gate=0;for(auto& v:voices)v={};}
 void releaseResources()override{}
 void edgeEvent(Edge e,int pos){
 auto& v=voices[e.k];v.held=e.v>0;
 if(e.v){v.delta=MathConstants<double>::twoPi*MidiMessage::getMidiNoteInHertz(e.k)/sr;v.vel=e.v/127.f;v.env=1;out.addEvent(MidiMessage::noteOn(1,e.k,(uint8)e.v),pos);}
 else out.addEvent(MidiMessage::noteOff(1,e.k),pos);
 }
 void off(int pos){
 if(running)for(int k=0;k<128;k++)if(voices[k].held)edgeEvent({0,k,0},pos);
 for(int j=0;j<on.n;j++){int k=on.v[j];out.addEvent(MidiMessage::noteOff(channel,k),pos);voices[k].held=false;}
 on={};gate=0;source=-1;
 }
 void fire(Pad p,int pos,int ch,int velocity,int trigger,int step=-1){
 off(pos);channel=ch;source=trigger;on=chord(live,p);
 if(step>=0&&live.clips[step].count>=0){
 on={};auto& c=live.clips[step];for(int i=0;i<c.count;i++){int key=c.notes[i].k;if(find(on.v,on.v+on.n,key)==on.v+on.n)on.v[on.n++]=key;}
 }
 for(int i=0;i<on.n;i++){
 int k=on.v[i];out.addEvent(MidiMessage::noteOn(ch,k,(uint8)velocity),pos);
 auto& v=voices[k];v.held=true;v.delta=MathConstants<double>::twoPi*MidiMessage::getMidiNoteInHertz(k)/sr;v.vel=velocity/127.f;v.env=1;
 }
 }
 void stop(int pos){off(pos);playing=-1;head=-1;running=false;}
 void processBlock(AudioBuffer<float>& audio,MidiBuffer& midi)override{
 ScopedNoDenormals denorm;audio.clear();out.clear();
 {SpinLock::ScopedTryLockType l(lock);if(l.isLocked()&&dirty){live=bank;score=prepared;dirty=false;
 if(running){off(0);cursor=fmod(cursor,double(score.start[live.length]));edge=0;
 while(edge<score.count&&score.edges[edge].t<cursor)++edge;
 for(int j=0;j<live.length;j++)if(score.start[j]<=cursor&&score.start[j+1]>cursor){auto clip=material(live,j);for(int n=0;n<clip.count;n++){auto note=clip.notes[n];int t=score.start[j]+note.t;if(t<cursor&&t+note.len>cursor)edgeEvent({0,note.k,note.v},0);}}
 }}}
 int cmd=command.exchange(0),a=audition.exchange(0);
 if(cmd){stop(0);if(cmd>0){running=true;cursor=0;edge=0;}}
 if(a&&!cmd){stop(0);if(a<=8)fire(live.pads[a-1],0,1,92,-2,a-1);else{channel=1;on.n=1;on.v[0]=a-100;edgeEvent({0,a-100,94},0);}gate=sr*.72;}
 double bpm=live.tempo;
 if(auto* ph=getPlayHead())if(auto pos=ph->getPosition()){
 if(pos->getIsPlaying()){transport=1;if(auto t=pos->getBpm())bpm=jlimit(30.,400.,*t);}
 else if(transport){transport=0;stop(0);}
 }

 auto it=midi.cbegin();float attack=1-exp(-1./(sr*(live.tone==2?.11:.005))),release=exp(-1./(sr*.085)),decay=exp(-1./(sr*.65));
 for(int i=0;i<audio.getNumSamples();++i){
 while(it!=midi.cend()&&(*it).samplePosition<=i){
 auto m=(*it).getMessage();++it;
 if(m.isNoteOn()){
 int k=m.getNoteNumber();stop(i);int j=0,pc=(k+120-live.key)%12;
 while(j<6&&scales[live.mode][j+1]<=pc)++j;
 Pad p=k>=36&&k<=43?live.pads[k-36]:Pad{j,0,0,0};
 fire(p,i,m.getChannel(),m.getVelocity(),k,k>=36&&k<=43?k-36:-1);playing=k>=36&&k<=43?k-36:-1;
 }else if(m.isNoteOff()){if(m.getNoteNumber()==source&&m.getChannel()==channel)stop(i);}
 else {if(m.isAllNotesOff()||m.isAllSoundOff())stop(i);out.addEvent(m,i);}
 }
 if(gate>0&&--gate<=0)off(i);
 if(running){
 if(cursor>=score.start[live.length]){off(i);cursor-=score.start[live.length];edge=0;}
 while(edge<score.count&&score.edges[edge].t<=cursor)edgeEvent(score.edges[edge++],i);
 if(i==0){int j=0;while(j+1<live.length&&score.start[j+1]<=cursor)++j;playing=j;head=int(cursor);}
 cursor+=480*bpm/(sr*60.);
 }
 if constexpr(!fx){
 float val=0;
 for(auto& v:voices){
 if(v.held)v.amp+=attack*(v.vel-v.amp);else v.amp*=release;
 if(v.amp<.00005f)continue;
 v.phase+=v.delta;if(v.phase>MathConstants<double>::twoPi)v.phase-=MathConstants<double>::twoPi;
 float x=v.phase;v.env*=decay;
 float y=sin(x)+.22f*sin(2*x)+.09f*sin(3*x);
 if(live.tone==0)y=y*(.23f+.77f*v.env)+.18f*v.env*sin(4*x);
 if(live.tone==2)y=.8f*y+.25f*sin(x*2);
 val+=v.amp*y;
 }
 float sample=live.tone==3?0:tanh(.105f*val);
 for(int c=0;c<audio.getNumChannels();c++)audio.setSample(c,i,sample);
 }
 }
 midi.swapWith(out);
 }
};
#include "View.h"
AudioProcessorEditor* Prism::createEditor(){return new View(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Prism();}
