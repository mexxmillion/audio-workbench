#include <juce_audio_processors/juce_audio_processors.h>
using namespace juce;
using State=AudioProcessorValueTreeState;
struct Spec {const char* name; float lo,hi,value;const char* unit;};
constexpr Spec spec[]={{"Cutoff",55,3000,270,"Hz"},{"Resonance",0,100,79,"%"},{"Envelope",0,100,68,"%"},{"Decay",30,900,176,"ms"},{"Accent",0,100,75,"%"},{"Glide",0,250,65,"ms"},{"Pulse mix",0,100,12,"%"},{"Drive",0,100,43,"%"},{"Output",-48,0,-9,"dB"}};
State::ParameterLayout layout(){
 State::ParameterLayout l;
 for(auto s:spec)l.add(std::make_unique<AudioParameterFloat>(ParameterID{s.name,1},s.name,NormalisableRange<float>(s.lo,s.hi,1.f,s.hi>500?.45f:1.f),s.value,AudioParameterFloatAttributes().withLabel(s.unit)));
 return l;
}
struct Core:AudioProcessor {
 State state{*this,nullptr,"VoltCore",layout()};
 std::atomic<float>* controls[9];
 Core():AudioProcessor(BusesProperties().withOutput("Output",AudioChannelSet::stereo(),true)){
  for(int i=0;i<9;i++)controls[i]=state.getRawParameterValue(spec[i].name);
 }
 bool isBusesLayoutSupported(const BusesLayout& b)const override{return b.getMainOutputChannelSet()==AudioChannelSet::stereo()||b.getMainOutputChannelSet()==AudioChannelSet::mono();}
 const String getName()const override{return "VoltCore";}
 bool acceptsMidi()const override{return true;}bool producesMidi()const override{return false;}bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return .1;}
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}void setCurrentProgram(int)override{}const String getProgramName(int)override{return "Volt";}void changeProgramName(int,const String&)override{}
 void getStateInformation(MemoryBlock&m)override{copyXmlToBinary(*state.copyState().createXml(),m);}
 void setStateInformation(const void*d,int n)override{if(auto x=getXmlFromBinary(d,n))if(x->hasTagName("VoltCore"))state.replaceState(ValueTree::fromXml(*x));}
 bool hasEditor()const override{return true;}
 AudioProcessorEditor*createEditor()override{return new GenericAudioProcessorEditor(*this);}
 struct Voice {
  int keys[128]{},vel[128]{},count=0;
  double phase=0;
  float pitch=36,env=0,accent=0,amp=0,z[4]{},dc=0;
  void note(int key,int velocity){
   for(int i=0;i<count;i++)if(keys[i]==key){
    for(int j=i+1;j<count;j++)keys[j-1]=keys[j];
    --count;break;
   }
   if(!velocity)return;
   if(!count){pitch=key;env=1;}
   if(velocity>=110)accent=1;
   else if(!count)accent=0;
   keys[count++]=key;vel[key]=velocity;
  }
  static float blep(float p,float d){
   if(p<d){float t=p/d-1;return -t*t;}
   if(p>1-d){float t=(p-1)/d+1;return t*t;}
   return 0;
  }
  float sample(float sr,float* a){
   int k=count?keys[count-1]:0;
   if(count)pitch+=(k-pitch)*(a[5]<1?1:1-std::exp(-3000/(sr*a[5])));
   float boost=accent*a[4]*.01f;
   float target=count?.54f+.002f*vel[k]+.33f*boost:0;
   amp+=(target-amp)*(target>amp?820:250)/sr;
   env*=std::exp(-1000/(sr*a[3]));accent*=std::exp(-10/sr);
   float freq=440*std::exp2((pitch-69)/12);
   float cutoff=jmin(.19f*sr,a[0]*std::exp2(env*a[2]*.059f+boost*2+.018f*(pitch-36)));
   float g=1-std::exp(-MathConstants<float>::twoPi*cutoff/(sr*4));
   float d=freq/(sr*4),sum=0;
   for(int sub=0;sub<4;sub++){
    float p=phase,q=p+.5f;if(q>=1)q-=1;
    float saw=2*p-1-blep(p,d),pulse=saw-(2*q-1-blep(q,d));
    phase+=d;if(phase>=1)phase-=1;
    float x=std::tanh((saw+(pulse-saw)*a[6]*.01f)*1.25f-z[3]*a[1]*.039f);
    for(auto& pole:z){pole+=g*(x-pole);x=pole;}
    sum+=x;
   }
   dc+=(sum*.25f-dc)*105/sr;
   return std::tanh((sum*.25f-dc)*(2+.055f*a[7]))*amp*Decibels::decibelsToGain(a[8]);
  }
 } voice;
 float sr=48000,a[9]{};
 void releaseResources()override{}
 void prepareToPlay(double rate,int)override{sr=rate;reset();}
 void reset()override{voice=Voice{};for(int i=0;i<9;i++)a[i]=controls[i]->load();}
 void processBlock(AudioBuffer<float>& b,MidiBuffer&m)override{
  ScopedNoDenormals guard;
  float target[9];for(int i=0;i<9;i++)target[i]=controls[i]->load();
  auto it=m.begin();
  for(int i=0;i<b.getNumSamples();i++){
   while(it!=m.end()&&(*it).samplePosition<=i){
    auto ev=*it;++it;if(ev.numBytes<3)continue;
    auto p=ev.data;int type=p[0]&240;
    if(type==144||type==128)voice.note(p[1]&127,type==144?p[2]&127:0);
    if(type==176&&(p[1]==120||p[1]==123))voice.count=0;
   }
   for(int j=0;j<9;j++)a[j]+=(target[j]-a[j])*300/sr;
   float y=voice.sample(sr,a);
   for(int ch=0;ch<b.getNumChannels();ch++)b.setSample(ch,i,y);
  }
  m.clear();
 }
};
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Core;}
