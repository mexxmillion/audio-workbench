#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
using namespace juce;
using namespace std;
using F=AudioParameterFloat;
enum {Mode,Cut,Res,Filt,Follow,Attack,Release,Drive,Air,Speed,Width,Chor,DL,DR,Feed,Tone,Echo,Room,Damp,Verb,Input,Mix,Output,X,Y,MapX,MapY,Base};
enum {Target,Rate,Length,Depth,Swing,A,H,R,Steps,Ties=Steps+16,Stride=Ties+15};
enum {Extra=Base+3*Stride,Chance=Extra+9,Alt=Chance+48,Slide=Alt+48,Roll=Slide+48,Timing=Roll+48,Power=Timing+48,PF=Power,PE,PD,PA,PC,PG,PP,PL,PR,PX,PY,PM,StepOn,Second=StepOn+3,DepthB=Second+5,AxisDepth=DepthB+5,Total=AxisDepth+2};
StringArray pages{"Level","Chance","Alt","Slide","Roll","Timing"};
StringArray targets{"Off","Filter Cutoff","Gate Mix","Pan Position","Drive Amount","Chorus Mix","Delay Mix","Reverb Mix","Filter Resonance","Exciter Air","Delay Feedback","Delay Tone","Filter Blend","Chorus Width","Chorus Rate","Reverb Size","Reverb Damping","Master Mix","Env Amount"};
constexpr int destinations=19;
StringArray switches{"Filter","Env Follower","Drive","Exciter","Chorus","Gate","Pan","Delay","Reverb","X","Y","Master","Lane 1","Lane 2","Lane 3"};
int mainTarget(int l){return l<3?Base+Stride*l:int(MapX)+l-3;}
int mainDepth(int l){return l<3?Base+Stride*l+Depth:AxisDepth+l-3;}
StringArray rates{"1/32","1/16 T","1/16","1/8 T","1/8","1/8 D","1/4","1/2"};
double beats[]={.125,1./6,.25,1./3,.5,.75,1,2};
StringArray patches{"Pocket Change","Velvet Triplets","Glass Carousel","Late Checkout","Broken Radio","Slow Current","Blank Canvas"};
float unit(float v){return jlimit(0.f,1.f,v);}
struct Pulse:AudioProcessor{
 vector<F*> p;
 vector<StringArray> options;
 atomic<bool> backwards[3]{};atomic<int> preset{0},head[3]{};
 atomic<float> meter{0};
 void param(String name,float lo,float hi,float val,StringArray items={},float interval=0){
 auto* q=new F(ParameterID("pf"+String((int)p.size()),1),name,NormalisableRange<float>(lo,hi,items.size()?1.f:interval),val,AudioParameterFloatAttributes().withStringFromValueFunction([items](float v,int){return items.size()?items[(int)v]:String(v,2);}));
 addParameter(q);p.push_back(q);options.push_back(items);}
 void pct(String n,float d){param(n,0,100,d);}
 void list(String n,StringArray items,int i){param(n,0,items.size()-1,i,items);}
 Pulse():AudioProcessor(BusesProperties().withInput("In",AudioChannelSet::stereo(),true).withOutput("Out",AudioChannelSet::stereo(),true)){
 list("Filter",{"LP 12","LP 24","HP 12","Band","Notch","Warm 24","Warm 12"},5);
 pct("Filter Cutoff",45);pct("Filter Resonance",26);pct("Filter mix",92);
 param("Env Amount",-100,100,14);param("Env Rise ms",1,150,8);param("Env Fall ms",10,800,130);
 pct("Drive",9);pct("Exciter Air",8);param("Chorus Rate Hz",.05,6,.35);pct("Chorus Width",55);pct("Chorus Mix",7);
 list("Delay Time L",rates,4);list("Delay Time R",rates,5);pct("Delay Feedback",32);pct("Delay Tone",65);pct("Delay Mix",10);
 pct("Reverb Size",54);pct("Reverb Damping",50);pct("Reverb Mix",8);param("Input dB",-24,12,0);pct("Master Mix",100);param("Out dB",-24,12,-1);
 pct("X",50);pct("Y",50);list("X axis",targets,1);list("Y axis",targets,6);
 for(int l=0;l<3;l++){
 String s="Lane "+String(l+1)+" ";
 list(s+"Target",targets,l+1);list(s+"Rate",rates,l==2?4:2);param(s+"Length",1,16,16,{},1);
 param(s+"Depth",-100,100,l==0?79:l==1?52:34);pct(s+"Swing",18);pct(s+"Attack",4);pct(s+"Hold",l==1?57:19);pct(s+"Release",l==1?23:70);
 for(int i=0;i<16;i++)pct(s+"Step "+String(i+1),l==0?array<int,16>{95,22,48,81,26,64,39,15,86,32,65,92,17,44,76,25}[i]:l==1?(i%4==2?42:100):(i*37+20)%101);
 for(int i=0;i<15;i++)param(s+"Tie "+String(i+1),0,1,l==1&&i%4==0,{},1);
 }
 for(int i=0;i<3;i++){
 String prefix="Lane "+String(i+1)+" ";
 list(prefix+"Range",{"Unipolar","Bipolar"},i==2);
 list(prefix+"Shape",{"Envelope","Glide","Hold"},0);
 list(prefix+"Direction",{"Forward","Reverse","Bounce"},0);}
 for(int page=1;page<6;page++)for(int i=0;i<48;i++)param("Lane "+String(i/16+1)+" "+pages[page]+" "+String(i%16+1),0,100,page==1?100:page==2?50:0,{},page==4?25:0);
 for(auto name:switches)list(name+" Power",{"Off","On"},1);
 for(int i=0;i<5;i++)list(switches[i<3?12+i:i+6]+" Target B",targets,0);
 for(int i=0;i<5;i++)param(switches[i<3?12+i:i+6]+" Depth B",-100,100,50);
 for(int i=0;i<2;i++)param(i?"Y Depth":"X Depth",-100,100,100);
 }
 float v(int i)const{return p[i]->get();}
 void set(int i,float a){auto q=p[i];q->beginChangeGesture();q->setValueNotifyingHost(q->convertTo0to1(a));q->endChangeGesture();}
 void load(int k){
 setTitle({});preset=k;
 for(int i=0;i<(int)p.size();i++)set(i,p[i]->convertFrom0to1(static_cast<AudioProcessorParameter*>(p[i])->getDefaultValue()));
 for(int l=0;l<3;l++){int b=Base+l*Stride;
 if(k==1){set(b+Rate,3);set(b+Length,12);set(b+Swing,0);set(b+H,8);set(b+R,52);for(int i=0;i<15;i++)set(b+Ties+i,i%3==0);}
 if(k==2){set(b+Length,15-l*2);set(b+Target,l==1?6:l+1);set(b+A,45);set(b+H,0);set(b+R,55);}
 if(k==3){set(b+Swing,61);set(b+Depth,40);set(b+Target,l==2?7:l+1);}
 if(k==4){set(b+Target,l==2?4:l+1);set(b+Depth,l==1?93:60);set(b+H,18);set(b+R,24);}
 if(k==5){set(b+Rate,6+l%2);set(b+Target,l==1?5:l+1);set(b+A,50);set(b+H,0);set(b+R,50);}
 if(k==6)set(b+Target,0);}
 if(k==1){set(Mode,6);set(Verb,22);set(Chor,19);}
 if(k==2){set(Mode,0);set(Cut,37);set(Res,48);set(Feed,49);}
 if(k==3){set(Drive,24);set(Follow,48);}
 if(k==4){set(Mode,3);set(Filt,68);set(Drive,33);}
 if(k==5){set(Verb,32);set(Chor,22);set(Echo,24);}
 if(k==6){for(int i:{Filt,Drive,Air,Chor,Echo,Verb,Follow,Output})set(i,0);set(Mix,100);}
 }
 const String getName()const override{return "Pulsefold";}
 bool acceptsMidi()const override{return false;}bool producesMidi()const override{return false;}bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return 30;}
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}void setCurrentProgram(int)override{}const String getProgramName(int)override{return {};}void changeProgramName(int,const String&)override{}
 bool hasEditor()const override{return true;}AudioProcessorEditor* createEditor()override;
 CriticalSection titleLock;
 String userTitle;
 String title(){const ScopedLock lock(titleLock);return userTitle;}
 void setTitle(String t){const ScopedLock lock(titleLock);userTitle=t;}
 static constexpr int payload=4*(Total+1);
 void writeValues(OutputStream& s){
  s.writeInt(preset);
  for(auto q:p)s.writeFloat(q->convertTo0to1(q->get()));
 }
 void getStateInformation(MemoryBlock& m)override{
  MemoryOutputStream s(m,false);writeValues(s);
  auto name=title();if(name.isNotEmpty())s.writeString(name);
 }
 bool saveSound(const File& file){
  MemoryOutputStream stream;
  stream.writeString("Pulsefold/1");writeValues(stream);
  if(!file.replaceWithData(stream.getData(),stream.getDataSize()))return false;
  setTitle(file.getFileNameWithoutExtension());updateHostDisplay();return true;
 }
 bool loadSound(const File& file){
  MemoryBlock bytes;
  if(file.getSize()!=payload+12||!file.loadFileAsData(bytes)||bytes.getSize()!=payload+12)return false;
  MemoryInputStream stream(bytes,false);
  if(stream.readString()!="Pulsefold/1"||stream.getPosition()!=12)return false;
  int index=stream.readInt();
  if(!isPositiveAndBelow(index,patches.size()))return false;
  array<float,Total> values;
  for(auto& value:values){
   value=stream.readFloat();
   if(!isfinite(value)||value<0||value>1)return false;
  }
  preset=index;
  for(int i=0;i<Total;i++)set(i,p[i]->convertFrom0to1(values[i]));
  setTitle(file.getFileNameWithoutExtension());updateHostDisplay();return true;
 }
 void setStateInformation(const void* d,int n)override{
 String name;
 if(n>payload&&n<=payload+1024){
  name=String::fromUTF8(static_cast<const char*>(d)+payload,n-payload);
  n=payload;
 }
 if(n!=payload&&n!=4*(Power+1)&&n!=4*(Alt+1)&&n!=4*(Chance+1)&&n!=4*(Extra+1))return;
 setTitle(name);
 MemoryInputStream s(d,n,false);preset=jlimit(0,patches.size()-1,s.readInt());for(int i=0;i<Total;i++){auto q=p[i];if(s.isExhausted()){if(i>=Power){q->setValueNotifyingHost(static_cast<AudioProcessorParameter*>(q)->getDefaultValue());continue;}if(i>=Chance){q->setValueNotifyingHost(i<Alt?1:i<Slide?.5f:0);continue;}q->setValueNotifyingHost((i-Extra)%3==0&&v(Base+((i-Extra)/3)*Stride)==3?1:0);continue;}float a=s.readFloat();if(n<=4*(Power+1)&&options[i].size()==destinations)a*=9.f/(destinations-1);if(isfinite(a))q->setValueNotifyingHost(unit(a));}}
 bool isBusesLayoutSupported(const BusesLayout& l)const override{return l.getMainInputChannelSet()==l.getMainOutputChannelSet()&&(l.getMainOutputChannelSet()==AudioChannelSet::mono()||l.getMainOutputChannelSet()==AudioChannelSet::stereo());}
 struct SV{float a=0,b=0;
 float run(float x,float g,float k,int t){
 float h=(x-(k+g)*a-b)/(1+g*(k+g)),m=a+g*h,z=b+g*m;a=m+g*h;b=z+g*m;return t==2?h:t==3?m*k:t==4?h+z:z;}};
 SV sv[2][2];
 // Four trapezoidal stages with nonlinear feedback. Solve the current
 // sample feedback equation with Newton iterations at 4x sample rate.
 struct Ladder{
 float state[4]{},previous=0;
 float run(float x,float G,float res,float colour,bool two){
 float feedback=3.78f*res,pre=1.45f+colour*4,acc=0;
 float g4=G*G*G*G;
 for(int i=1;i<=4;i++){
 float in=pre*(previous+(x-previous)*(.25f*i));
 float memory=(1-G)*(state[3]+G*(state[2]+G*(state[1]+G*state[0])));
 float a=in-feedback*memory,b=feedback*g4,u=a/(1+b);
 for(int j=0;j<2;j++){float t=tanhf(u);u-=(u+b*t-a)/(1+b*(1-t*t));}
 float z=tanhf(u),mid=0;
 for(int j=0;j<4;j++){float d=G*(z-state[j]);z=d+state[j];state[j]=z+d;if(j==1)mid=z;}
 acc+=two?mid:z;
 }
 previous=x;return acc*.25f*(1+.74f*feedback)/pre;}
 } ladder[2];
 AudioBuffer<float> ring,mod;
 Reverb reverb;
 float env=0,low[2]{},dark[2]{},smooth[Base]{},mv[destinations]{},power[Second]{};
 int64_t pos=0;double sr=44100,clockBeat=0,phase=0,lag[2]{};
 void prepareToPlay(double s,int)override{
 sr=s;ring.setSize(2,int(s*5));mod.setSize(2,int(s*.05));ring.clear();mod.clear();pos=0;phase=clockBeat=env=0;
 for(int c=0;c<2;c++){ladder[c]={};low[c]=dark[c]=lag[c]=0;for(auto& f:sv[c])f={};}
 for(int j=Power;j<Second;j++)power[j]=v(j);fill_n(mv,destinations,0);mv[2]=1;for(int i=0;i<Base;i++)smooth[i]=v(i);
 reverb.setSampleRate(sr);reverb.reset();}
 void releaseResources()override{}
 static float shape(float t,float a,float h,float r){
 float scale=max(1.f,a+h+r);t*=scale;
 return t<a?t/a:t<a+h?1:r>0?unit(1-(t-a-h)/r):0;}
 static float contour(const float* a,int j,float phase,bool bi,int style,bool reverse){
 int n=a[Length],start=j,end=j;
 while(start>0&&a[Ties+start-1])--start;
 while(end+1<n&&a[Ties+end])++end;
 float t=((reverse?end-j:j-start)+phase)/(end-start+1);
 float value=a[Steps+j];
 if(style==1){
 int next=reverse?(start+n-1)%n:(end+1)%n;value=a[Steps+(reverse?end:start)];phase=t;
 value+=(a[Steps+next]-value)*phase*phase*(3-2*phase);}
 if(style==2)value=a[Steps+(reverse?end:start)];
 float envGain=style==0?shape(t,a[A]*.01f,a[H]*.01f,a[R]*.01f):1.f;
 return (bi?value*.02f-1:value*.01f)*envGain;
 }
 void processBlock(AudioBuffer<float>& buf,MidiBuffer&)override{
 ScopedNoDenormals nd;
 double bpm=120;
 if(auto ph=getPlayHead())if(auto info=ph->getPosition()){
 if(auto tempo=info->getBpm())bpm=jlimit(20.,500.,*tempo);
 if(info->getIsPlaying())if(auto ppq=info->getPpqPosition())clockBeat=*ppq;}
 float data[Total];for(int i=0;i<Total;i++)data[i]=v(i);
 Reverb::Parameters rp;rp.wetLevel=.34;rp.dryLevel=0;
 float slew=1-exp(-1/(.002*sr)),up=1-exp(-1000/(sr*data[Attack])),down=1-exp(-1000/(sr*data[Release]));
 int size=ring.getNumSamples(),ms=mod.getNumSamples();
 double delay[2];for(int c=0;c<2;c++)delay[c]=min(size-2.,sr*60/bpm*beats[int(data[DL+c])]);
 float peak=0;
 for(int i=0;i<buf.getNumSamples();i++){
 auto s=smooth;for(int j=0;j<Base;j++)s[j]+=slew*(data[j]-s[j]);
 float src[]={buf.getSample(0,i),buf.getSample(buf.getNumChannels()-1,i)},z[2],dest[destinations]{};
 float amp=max(abs(src[0]),abs(src[1]));env+=(amp-env)*(amp>env?up:down);
 for(int j=Power;j<Second;j++)power[j]+=slew*(data[j]-power[j]);
 for(int j=0;j<2;j++){
 float axis=(s[X+j]*.02f-1)*power[PX+j];
 dest[int(data[MapX+j])]+=axis*data[AxisDepth+j]*.01f;
 dest[int(data[Second+3+j])]+=axis*data[DepthB+3+j]*.01f;}
 float gate=1;
 for(int l=0;l<3;l++){
 auto a=data+Base+l*Stride;int n=a[Length],target=a[Target];
 double q=clockBeat/beats[int(a[Rate])];auto extra=data+Extra+l*3;double cycle=floor(q/n);q-=cycle*n;
 bool rev=extra[2]==1||(extra[2]==2&&fmod(cycle,2.)!=0);
 int pair=2*int(q*.5);double split=1+(pair+1<n?a[Swing]*.004:0),f=q-pair;
 int j=min(n-1,pair+(f>=split));backwards[l].store(rev,memory_order_relaxed);if(rev)j=n-1-j;head[l].store(j,memory_order_relaxed);
 int other=data[Second+l];if((!target&&!other)||!data[StepOn+l])continue;
 float phaseInStep=f<split?f/split:(f-split)/(2-split);
 int cell=16*l+j;
 float delayPart=data[Timing+cell]*.0075f;
 int repeats=1+roundToInt(data[Roll+cell]*.04f);
 float local=unit((phaseInStep-delayPart)/(1-delayPart));
 float pulse=local*repeats;pulse-=floorf(pulse);
 float value=contour(a,j,pulse,extra[0],extra[1],rev),d=a[Depth]*.01f;
 float glide=data[Slide+cell]*.01f;
 if(glide>0&&local<glide){
 float prev=contour(a,(j+(rev?1:n-1))%n,.99999f,extra[0],extra[1],rev);
 float u=local/glide;value=prev+(value-prev)*u*u*(3-2*u);}
 if(fmod(cycle,2.)!=0)value*=data[Alt+cell]*.02f;
 if(repeats>1)value*=extra[1]==0?unit((1-pulse)*10):unit((.84f-pulse)*14);
 value=jlimit(extra[0]?-1.f:0.f,1.f,value);
 float probability=data[Chance+16*l+j];
 bool skip=phaseInStep<delayPart;
 if(probability<100){
 uint32_t seed=uint32_t(int64_t(cycle))*0x9e3779b9u+uint32_t(1+16*l+j)*0x85ebca6bu;
 seed^=seed>>16;seed*=0x7feb352du;seed^=seed>>15;
 skip|=(seed%10000)*.01f>=probability;}
 auto route=[&](int id,float depth){
 if(id==2){float u=extra[0]?.5f+.5f*value:value;
 gate*=1-abs(depth)+abs(depth)*(skip?0.f:depth<0?1-u:u);}
 else if(id&&!skip)dest[id]+=depth*value;};
 route(target,d);route(other,data[DepthB+l]*.01f);}
 dest[1]+=power[PE]*jlimit(-1.f,1.f,s[Follow]*.01f+dest[18])*unit(env*3);
 dest[2]=unit(gate+dest[2]);
 for(int j=1;j<destinations;j++)mv[j]+=slew*(dest[j]-mv[j]);
 auto amount=[&](int id,int m){return unit(s[id]*.01f+mv[m]);};
 float hz=25*exp2f(9.49f*unit(s[Cut]*.01f+.59f*mv[1])),g=tanf(3.14159265f*min(.43f,float(hz/sr))),k=1.85f-1.62f*amount(Res,8);
 float drive=power[PD]*amount(Drive,4),air=power[PA]*amount(Air,9),pan=power[PP]*jlimit(-1.f,1.f,mv[3]),gain=Decibels::decibelsToGain(s[Input]),out=Decibels::decibelsToGain(s[Output]);
 float taps[2];
 for(int c=0;c<2;c++){
 auto read=[&](AudioBuffer<float>& b,double dt){int len=b.getNumSamples(),idx=(pos%len+len-int(dt))%len;auto r=b.getReadPointer(c);return r[idx]+float(dt-int(dt))*(r[(idx+len-1)%len]-r[idx]);};
 float x=src[c]*gain;
 int mode=data[Mode];float y=sv[c][0].run(x,g,k,mode);float y2=sv[c][1].run(y,g,1.42,0);
 if(mode>=5){
 float w=tanf(.78539816f*min(.43f,float(hz/sr)));
 y=ladder[c].run(x,w/(1+w),amount(Res,8),drive,mode==6);}
 x+=power[PF]*amount(Filt,12)*((mode==1?y2:y)-x);
 low[c]+=float(1-exp(-12000/sr))*(x-low[c]);x+=air*(x-low[c]);
 x+=drive*(tanhf(x*(1+drive*9))*.72f-x);
 mod.setSample(c,pos%ms,x);
 x+=power[PC]*amount(Chor,5)*.65f*(read(mod,sr*(.014+.0095*amount(Width,13)*sin(phase+c*1.8)))-x);
 x*=(1+power[PG]*(mv[2]-1))*sqrtf(1+(c?pan:-pan));
 if(!lag[c])lag[c]=delay[c];lag[c]+=slew*.1*(delay[c]-lag[c]);
 dark[c]+=(.015f+.88f*amount(Tone,11))*(read(ring,lag[c])-dark[c]);taps[c]=dark[c];
 z[c]=x;}
 for(int c=0;c<2;c++){ring.setSample(c,pos%size,tanhf(power[PL]*(z[c]+taps[1-c]*amount(Feed,10)*.9f)));z[c]+=power[PL]*amount(Echo,6)*taps[c];}
 if(i%32==0){rp.roomSize=amount(Room,15)*.9f;rp.damping=amount(Damp,16);reverb.setParameters(rp);}
 float left=z[0]*power[PR],right=z[1]*power[PR];reverb.processStereo(&left,&right,1);
 z[0]+=left*power[PR]*amount(Verb,7);z[1]+=right*power[PR]*amount(Verb,7);
 if(buf.getNumChannels()==1)z[0]=(z[0]+z[1])*.5f;
 for(int c=0;c<buf.getNumChannels();c++){float y=out*(src[c]+amount(Mix,17)*(z[c]-src[c]));y=src[c]+power[PM]*(y-src[c]);buf.setSample(c,i,y);peak=max(peak,abs(y));}
 clockBeat+=bpm/(60*sr);phase+=6.2831853*jlimit(.05f,6.f,s[Speed]+mv[14]*5.95f)/sr;if(phase>6.2831853)phase-=6.2831853;
 ++pos;
 }meter=max(peak,meter.load()*.94f);
 }
};
struct Panel:AudioProcessorEditor,Timer{
 Pulse& f;
 int lane=0,active=-1,previous=-1;float origin=0,held=0,endPoint=0;
 using Box=Rectangle<float>;
 vector<pair<Box,int>> hits;
 Colour bg{0xff171717},card{0xffe6ded3},slot{0xff242322},ink{0xff151413},dim{0xff302d29},mint{0xffff800d},gold{0xffffc133},sky{0xff90c9ef},paper{0xfff8f3eb},blue{0xffaec8dc},key{0xffe7dfd4},yellow{0xffffcd42};
 Box pad{776,86,190,114},grid{30,495,940,148};
 Panel(Pulse& proc):AudioProcessorEditor(proc),f(proc){setSize(1000,722);startTimerHz(30);}
 bool matrix=false;
 array<float,Total> shown{};
 int previousView=-1,previousHead[3]{-1,-1,-1};
 float previousPeak=-1;
 void timerCallback()override{
 int view=((((f.preset.load()*3+lane)*6+page)*4+tool)*2+int(stacked))*4+2*int(undo[lane].empty())+int(redo[lane].empty());
 auto title=f.title();
 bool refresh=view!=previousView||title!=shownTitle;
 shownTitle=title;
 previousView=view;
 for(int i=0;i<Total;i++){float next=f.v(i);if(next!=shown[i]){shown[i]=next;refresh=true;}}
 if(refresh)repaint();
 else{
 float peak=roundf(f.meter.load()*260);
 if(peak!=previousPeak){previousPeak=peak;repaint(860,44,124,14);}
 for(int l=0;l<3;l++){int pos=f.head[l]+16*int(f.backwards[l]);if(pos!=previousHead[l]){previousHead[l]=pos;if(stacked||l==lane)repaint(23,485,954,192);}}
 }
 }
 int base(){return Base+lane*Stride;}
 void paint(Graphics& g)override{
 hits.clear();
 g.setGradientFill(ColourGradient(Colour(0xfff0e9e0),0,0,Colour(0xffd8cfc2),300,722,false));g.fillAll();
 auto grad=[&](Box r,Colour hi,Colour lo){g.setGradientFill(ColourGradient(hi,r.getX(),r.getY(),lo,r.getX(),r.getBottom(),false));};
 auto frame=[&](Box r){
 g.setColour(paper);g.drawRoundedRectangle(r.translated(0,1),9,1.5f);
 g.setColour(Colour(0xffaa9f91));g.drawRoundedRectangle(r,9,1);
 grad(r,Colour(0xffebe4db),Colour(0xffe1d8cc));g.fillRoundedRectangle(r.reduced(.6f),9);};
 auto glass=[&](Box r){
 g.setColour(paper);g.fillRoundedRectangle(r.expanded(1.5f).translated(0,.6f),7);
 g.setColour(Colour(0xff756f65));g.fillRoundedRectangle(r.expanded(.75f),6);
 grad(r,Colour(0xff111111),Colour(0xff222120));g.fillRoundedRectangle(r,6);};
 auto cap=[&](Box r,Colour c){
 r=r.reduced(.8f,1.5f).translated(0,-.5f);
 for(int i=3;i>0;i--){g.setColour(Colours::black.withAlpha(.09f));g.fillRoundedRectangle(r.translated(0,2).expanded(i*.52f),5);}
 g.setColour(c.darker(.85f));g.fillRoundedRectangle(r.translated(0,1.6f),5);
 g.setColour(c.darker(.34f));g.fillRoundedRectangle(r,5);
 g.setColour(c.interpolatedWith(Colours::white,.68f));g.fillRoundedRectangle(r.reduced(.65f),4.5f);
 grad(r,c.brighter(.065f),c.darker(.10f));g.fillRoundedRectangle(r.reduced(1.3f).translated(0,.4f),4);};

 Colour accent=lane==0?mint:lane==1?gold:sky;
 auto rect=[&](Box r,Colour c,float rad=5){g.setColour(c);g.fillRoundedRectangle(r,rad);};
 auto label=[&](Box r,String t,Colour c,float size=13,bool bold=false){g.setColour(c);g.setFont(Font(FontOptions("Helvetica Neue",bold?"Bold":"Medium",size)));g.drawText(t,r,Justification::centred);};
 auto btn=[&](Box r,int id,String t,Colour c){hits.push_back({r,id});bool selected=(id>=520&&id<523&&id==520+lane)||(id>=570&&id<574&&id==570+tool)||(id>=581&&id<=586&&id==581+page);
 cap(r,selected?yellow:id==630||id==574||id==587||id==Mode?blue:key);
 label(r,t,ink.withAlpha(c.getFloatAlpha()),id==500?16:13,true);};
 auto choice=[&](Box r,int id,String prefix=""){btn(r,id,prefix+f.options[id][int(f.v(id))]+"  ▾",ink);};
 auto knob=[&](float x,float y,int id,String title,Colour c){
 Box r(x-34,y-43,68,86);hits.push_back({r,id});if(!g.clipRegionIntersects(r.toNearestInt()))return;
 label(r.withHeight(17),title,ink,13,true);
 float val=f.v(id),a=f.p[id]->convertTo0to1(val);
 float angle=4.84f*a-2.42f;
 bool black=id==Input||id==Output;
 Colour body=black?Colour(0xff343331):id==Mix||id==Filt||id==base()+R?Colour(0xffff7907):id==Width||id==Tone?blue:Colour(0xffdad1c5);
 for(int n=0;n<=24;n++){
 float t=n*4.84f/24-2.42f,rad=n%6==0?25:23.5f;
 g.setColour(ink);g.drawLine(x+21*sinf(t),y-21*cosf(t),x+rad*sinf(t),y-rad*cosf(t),n%6==0?1.45f:.9f);}
 Box disc(x-17.5f,y-17.5f,35,35);
 for(int n=7;n>0;n--){g.setColour(Colours::black.withAlpha(.052f));g.fillEllipse(disc.translated(0,4).expanded(n*.78f));}
 grad(disc,body,body.darker(1.15f));g.fillEllipse(disc.translated(0,2.6f));
 grad(disc,body.interpolatedWith(Colours::white,black?.25f:.65f),body.darker(.32f));g.fillEllipse(disc);
 grad(disc,body.brighter(.085f),body.darker(.125f));g.fillEllipse(disc.reduced(1.25));
 g.setColour(black?paper:ink);g.drawLine(x+5*sinf(angle),y-5*cosf(angle),x+17*sinf(angle),y-17*cosf(angle),2.65f);
 String t=String(roundToInt(val));
 if(id==Cut){float hz=25*exp2f(9.49*a);t=hz>1000?String(hz/1000,2)+" k":String(roundToInt(hz))+" Hz";}
 else if(id==Speed)t=String(val,2);
 else if(id!=Output&&id!=Input&&id!=Attack&&id!=Release&&id!=base()+Length)t+="%";
 label(r.withTop(y+23),t,ink,13,true);};
 for(int i=0;i<3;i++){
 Path mark;mark.addRoundedRectangle(29+i*11,26,9,17,2.5f);mark.applyTransform(AffineTransform::shear(-.42f,0).translated(14,0));
 g.setColour(Colour(0xfff86c03));g.fillPath(mark);}
 label({64,6,148,52},"pulsefold",ink,34,true);
 auto powerKey=[&](float x,float y,int id,String name="",float width=23){
 bool on=f.v(id)>.5;Box box(x,y,width,24);
 hits.push_back({box,id});cap(box,on?yellow:key);
 float cx=x+12,cy=y+12;
 g.setColour(on?ink:Colour(0xff766e64));
 Path p;p.addCentredArc(cx,cy,5.4,5.4,0,.57f,5.71f,true);
 g.strokePath(p,PathStrokeType(1.7f,PathStrokeType::curved,PathStrokeType::rounded));g.drawLine(cx,cy-6.5f,cx,cy-.5f,1.8f);
 if(name.isNotEmpty())label(box.withTrimmedLeft(20).withTrimmedRight(4),name,on?ink:dim,12,true);
 };
 btn({211,17,85,35},630,matrix?"Effects":"Matrix",ink);
 for(float x:{9.f,991.f})for(float y:{9.f,713.f}){
 Box bolt(x-5,y-5,10,10);grad(bolt,paper,Colour(0xff958c81));g.fillEllipse(bolt);
 g.setColour(dim);g.drawEllipse(bolt,.6f);g.drawLine(x-3,y,x+3,y,1.3);g.drawLine(x,y-3,x,y+3,1.3);}
 btn({305,17,32,35},501,"<",mint);auto name=f.title();btn({340,17,188,35},500,(name.isEmpty()?patches[f.preset.load()]:name)+"   ▾",ink);btn({531,17,32,35},502,">",mint);
 powerKey(575,22,PG,"Gate",59);powerKey(637,22,PP,"Pan",56);
 powerKey(696,22,PX,"X",41);powerKey(740,22,PY,"Y",41);powerKey(784,22,PM,"Master",73);
 btn({865,13,56,30},503,"Save",ink);btn({924,13,56,30},504,"Load",ink);
 rect({866,47,113,6},Colour(0xffb4a99b),3);rect({866,47,113*unit(f.meter.load()),6},f.meter>=1?Colours::red:mint,3);
 if(matrix){
 frame({16,68,968,260});
 auto header=[&](float x,float w,String t){label({x,74,w,25},t,dim,12,true);};
 header(34,120,"SOURCE");header(166,260,"TARGET A");header(433,104,"DEPTH A");header(560,260,"TARGET B");header(829,104,"DEPTH B");
 for(int l=0;l<5;l++){
 float y=102+l*44;
 int enable=l<3?StepOn+l:PX+l-3;
 powerKey(35,y+4,enable,l<3?"Step "+String(l+1):l==3?"X axis":"Y axis",115);
 for(int side=0;side<2;side++){
 float x=166+side*394;
 int target=side?Second+l:mainTarget(l),depth=side?DepthB+l:mainDepth(l);
 choice({x,y,260,32},target);
 Box r(x+267,y,104,32);hits.push_back({r,depth});glass(r);
 float val=f.v(depth);
 label(r,String(val>0?"+":"")+String(roundToInt(val))+"%",paper,14,true);
 rect({r.getCentreX()+min(0.f,val*.46f),y+26,max(1.f,abs(val)*.46f),2},val>=0?mint:sky,1);
 }}
 }else{
 auto group=[&](float x,float y,float w,String name,int id){frame({x,y,w,126});powerKey(x+7,y+4,id);g.setColour(f.v(id)?ink:Colour(0xff7e756b));g.setFont(Font(FontOptions("Helvetica Neue","Bold",14)));g.drawText(name,Box(x+36,y+3,w-42,26),Justification::centredLeft);};
 group(16,68,236,"FILTER",PF);choice({120,73,120,24},Mode);
 group(260,68,237,"ENV FOLLOWER",PE);group(505,68,239,"CHORUS",PC);
 frame({16,202,159,126});powerKey(21,206,PD,"Drive",67);powerKey(91,206,PA,"Exciter",79);
 group(183,202,310,"STEREO DELAY",PL);group(501,202,243,"REVERB",PR);
 String names[]={"Cutoff","Reso","Blend","Amount","Rise ms","Fall ms","Drive","Air","Hz","Width","Mix","L","R","Regen","Tone","Mix","Size","Damp","Mix","In dB","Mix","Out dB"};
 auto row=[&](float x,float y,int first,int n,float gap,Colour c){for(int j=0;j<n;j++)knob(x+j*gap,y,first+j,names[first+j-1],c);};
 row(58,143,Cut,3,76,mint);row(302,143,Follow,3,76,mint);row(548,143,Speed,3,76,sky);
 row(59,277,Drive,2,73,gold);choice({194,239,88,32},DL,"L  ");choice({194,280,88,32},DR,"R  ");
 row(321,277,Feed,3,67,sky);row(543,277,Room,3,79,sky);
 frame({752,68,232,260});glass(pad);hits.push_back({pad,510});
 g.setColour(slot);for(int i=1;i<4;i++){g.drawVerticalLine(776+190*i/4,86,200);g.drawHorizontalLine(86+114*i/4,776,966);}
 float px=776+1.9f*f.v(X),py=200-1.14f*f.v(Y);g.setGradientFill(ColourGradient(mint.withAlpha(.5f),px,py,mint.withAlpha(0.f),px+20,py,true));g.fillEllipse(px-20,py-20,40,40);g.setColour(mint);g.fillEllipse(px-5,py-5,10,10);
 choice({762,207,104,23},MapX,"X   ");choice({870,207,104,23},MapY,"Y   ");row(795,277,Input,3,73,gold);
 }
 frame({16,341,968,368});
 int b=base();
 for(int l=0;l<3;l++){int id=Base+l*Stride;float y=352+31*l;Colour c=l==0?mint:l==1?gold:sky;
 powerKey(22,y+1,StepOn+l);btn({46,y,29,27},520+l,"0"+String(l+1),c);
 
 choice({77,y,120,27},id);}
 label({195,356,83,20},"RATE",dim,12,true);choice({199,383,75,35},b+Rate);
 int ids[]={Length,Depth,Swing,A,H,R};String ns[]={"Steps","Depth","Swing","Attack","Hold","Release"};
 for(int i=0;i<6;i++)knob(315+67*i,397,b+ids[i],ns[i],accent);
 glass({700,353,270,54});
 float values[]={f.v(b+A),f.v(b+H),f.v(b+R)};
 float span=max(100.f,values[0]+values[1]+values[2]);
 float handle=710;
 for(int j=0;j<3;j++){
 handle+=250*values[j]/span;
 float cy=j==2?399:361;
 hits.push_back({{handle-8,cy-9,16,18},550+j});
 g.setColour(accent);g.fillEllipse(handle-4,cy-4,8,8);}
 hits.push_back({{700,353,270,54},560});
 Path env;for(int x=0;x<=250;x++){float h=Pulse::shape(x/250.f,f.v(b+A)*.01,f.v(b+H)*.01,f.v(b+R)*.01);if(!x)env.startNewSubPath(710,399-h*38);else env.lineTo(710+x,399-h*38);}
 g.setColour(accent);g.strokePath(env,PathStrokeType(2));
 btn({700,414,58,27},530,"< Shift",dim);btn({762,414,58,27},531,"Shift >",dim);auto die=[&](float x,float y,int id,bool full,Colour col){
 Box box(x,y,32,27);hits.push_back({box,id});cap(box,key);
 g.setColour(ink);g.drawRoundedRectangle(x+7,y+4,18,18,3,1.3f);
 for(int k=0;k<5;k++){if(!full&&k>1)break;
 float dx[]={11,21,11,21,16},dy[]={8,18,18,8,13};
 g.fillEllipse(x+dx[k]-1.65f,y+dy[k]-1.65f,3.3f,3.3f);}};
 die(830,414,590,false,accent);die(868,414,591,true,accent);btn({908,414,62,27},533,"Clear",dim);
 int n=f.v(b+Length);float w=940.f/n;
 int extra=Extra+lane*3;
 String tools[]={"Draw","Line","Tie","Erase"};
 for(int k=0;k<4;k++){Box r(30+k*62,452,58,28);btn(r,570+k,tools[k],dim);}
 choice({294,452,107,28},extra);choice({407,452,107,28},extra+1);choice({520,452,107,28},extra+2);
 btn({652,452,72,28},574,"Tie all",accent);btn({730,452,72,28},575,"Split all",dim);
 btn({824,452,70,28},576,"Undo",undo[lane].empty()?dim.withAlpha(.45f):ink);
 btn({900,452,70,28},577,"Redo",redo[lane].empty()?dim.withAlpha(.45f):ink);
 glass({24,486,952,190});
 if(stacked){
 for(int l=0;l<3;l++){
 float y=492+61*l;int count=f.v(Base+Stride*l+Length);float step=804.f/count;
 Colour c=l==0?mint:l==1?gold:sky;
 btn({30,y+13,49,27},520+l,"0"+String(l+1),c);
 hits.push_back({{86,y,804,55},600+l});
 for(int i=0;i<count;i++){
 float x=86+i*step,h=f.v(pageBase(l)+i)*.55f,zero=(page==2||(!page&&f.v(Extra+3*l)))?27.5f:0;
 rect({x,y,step-3,55},i%4?bg:slot,2);
 rect({x,y+55-max(h,zero),step-3,max(1.f,abs(h-zero))},c.withAlpha(i==f.head[l]?.95f:.55f),1);
 if(i==f.head[l])rect({x,y,step-3,2},paper,1);
 if(i<count-1&&f.v(Base+Stride*l+Ties+i))rect({x+step*.5f,y+56,step,2},c,1);}
 die(899,y+13,610+l*2,false,c);die(937,y+13,611+l*2,true,c);}
 }else{
 hits.push_back({grid,540});hits.push_back({{30,646,940,34},541});
 float a[Stride];for(int k=0;k<Stride;k++)a[k]=f.v(b+k);
 bool bi=page==2||(!page&&f.v(extra)),reverse=f.v(extra+2)==1||(f.v(extra+2)==2&&f.backwards[lane]);
 float zero=bi?569:643,scale=bi?74:148;
 for(int i=0;i<n;i++){
 float x=30+i*w,mid=x+w*.5f,top=643-f.v(editBase()+i)*1.48f;
 bool lit=i==f.head[lane],left=i&&a[Ties+i-1],right=i+1<n&&a[Ties+i];
 rect({x,495,w-3,148},i%4==0?slot:bg,3);
 if(bi)rect({x,568,w-3,2},paper.withAlpha(.5f),0);
 if(abs(top-zero)>0.1f)rect({x,min(top,zero),w-3,abs(top-zero)},accent.withAlpha(lit?.62f:.32f),1);
 rect({x,top-1,w-3,2},accent,1);
 if(page){float raw=f.v(editBase()+i);String text=page==4?String(1+roundToInt(raw*.04f))+"x":String(roundToInt(raw*(page==2?2.f:page==5?.75f:1.f)))+"%";
 label({x,552,w-3,32},text,paper,13,true);}
 else{
 Path trace;
 for(int m=0;m<=72;m++){
 float u=m/72.f;
 float yy=zero-scale*Pulse::contour(a,i,reverse?1-u:u,bi,f.v(extra+1),reverse);
 if(!m)trace.startNewSubPath(x,yy);else trace.lineTo(x+(w-3)*u,yy);}
 g.setColour(lit?paper:accent);g.strokePath(trace,PathStrokeType(1.7f));
 }if(lit)rect({x,488,w-3,3},accent,1);
 if(i<n-1)rect({mid,662,w,3},right?accent:Colour(0xff625e58),1);
 Box dot(mid-15,649,30,25);cap(dot,left||right?accent:key);
 label(dot,String(i+1),ink,12,true);
 }
 }
 btn({30,678,137,24},580,"Patterns  +",accent);
 for(int k=0;k<6;k++){
 Box r(177+86*k,678,81,24);btn(r,581+k,pages[k],dim);
 }
 btn({704,678,103,24},587,stacked?"Single lane":"Stack lanes",accent);
 label({810,678,162,24},"2 vary   /   5 random",dim,12);
 }
 int page=0;bool stacked=false;
 int pageBase(int l){return page?Chance+(page-1)*48+16*l:Base+Stride*l+Steps;}
 int editBase(){return pageBase(lane);}
 using Pattern=array<float,121>;
 Pattern copied{};bool hasCopy=false;
 vector<Pattern> undo[3],redo[3];
 int field(int k){return k<31?base()+Steps+k:k<47?Chance+16*lane+k-31:k<50?Extra+lane*3+k-47:k<57?base()+1+k-50:Alt+48*((k-57)/16)+16*lane+(k-57)%16;}
 Pattern snapshot(){Pattern out;for(int k=0;k<121;k++)out[k]=f.v(field(k));return out;}
 void restore(const Pattern& pat){for(int k=0;k<121;k++)if(f.v(field(k))!=pat[k])f.set(field(k),pat[k]);}
 void saveEdit(){auto& u=undo[lane];if(u.size()>=64)u.erase(u.begin());u.push_back(snapshot());redo[lane].clear();}
 void history(bool forward){auto& src=forward?redo[lane]:undo[lane];auto& dst=forward?undo[lane]:redo[lane];if(!src.empty()){dst.push_back(snapshot());restore(src.back());src.pop_back();}}
 int tool=0,anchor=0;float anchorValue=0;
 float neutral(){return page==1?100:page==2?50:page?0:f.v(Extra+lane*3)?50.f:0.f;}
 void stroke(float x,float y,bool right){
 int b=base(),n=f.v(b+Length),i=jlimit(0,n-1,int((x-30)*n/940.f));
 float value=right||tool==3?neutral():100*unit((643-y)/148.f);
 if(previous<0){anchor=i;anchorValue=value;}
 if(undo[lane].empty())return;auto& before=undo[lane].back();
 if(tool==2||active==541){
 Pattern pat=before;
 if(i==anchor&&active==541&&n>1){
 int link=jlimit(0,n-2,int(round((x-30)*n/940.f))-1);
 pat[16+link]=right?0:1-before[16+link];}
 else for(int k=min(anchor,i);k<max(anchor,i);k++)pat[16+k]=right?0:1;
 restore(pat);
 }else if(tool==1&&!right){
 Pattern pat=before;
 for(int k=min(anchor,i);k<=max(anchor,i);k++)pat[k+(page==0?0:page==1?31:57+16*(page-2))]=i==anchor?value:anchorValue+(value-anchorValue)*(k-anchor)/(i-anchor);
 restore(pat);
 }else{
 if(previous>=0&&previous!=i){float old=f.v(editBase()+previous);for(int j=min(previous,i)+1;j<max(previous,i);j++)f.set(editBase()+j,old+(value-old)*(j-previous)/(i-previous));}
 f.set(editBase()+i,value);}
 previous=i;}
 void patterns(Box r){
 PopupMenu menu;
 auto group=[&](String name,int first,StringArray entries){PopupMenu sub;for(auto title:entries)sub.addItem(first++,title);menu.addSubMenu(name,sub);};
 group("LFO",1,{"Sine","Triangle","Ramp up","Ramp down","Square","Random square","Random triangle"});
 group("Arps",10,{"Major climb","Minor descent","Octave bounce","Pendulum","Fifths","Spiral","Broken seventh","Outside in"});
 group("Rolls",20,{"Two steps","Three steps","Four steps","Half level","All on","Alternate","Fall","Rise","Rolling accents","Rolling triplets"});
 group("Grooves",30,{"Tresillo","Backbeat","Offbeat lift","Broken shuffle","Two-step","Ghost notes","Syncopated push","Dotted pulse"});
 StringArray hitsList;for(int k=1;k<=f.v(base()+Length);k++)hitsList.add(String(k)+" of "+String(int(f.v(base()+Length))));
 group("Euclidean pulses",40,hitsList);
 menu.addSeparator();menu.addItem(70,"Copy lane pattern");menu.addItem(71,"Paste lane pattern",hasCopy);
 menu.addItem(72,"Reset chance to 100%");
 menu.showMenuAsync(PopupMenu::Options().withTargetScreenArea(localAreaToGlobal(r.toNearestInt())),[safe=Component::SafePointer<Panel>(this)](int k){if(safe&&k)safe->apply(k);});
 }
 void apply(int k){
 if(k==70){copied=snapshot();hasCopy=true;return;}
 saveEdit();if(k==71){restore(copied);return;}
 auto pat=snapshot();int n=f.v(base()+Length);
 for(int i=0;i<16;i++)pat[31+i]=100;
 if(k==72){restore(pat);return;}
 page=0;tool=0;for(int i=57;i<121;i++)pat[i]=i<73?50:0;
 fill(pat.begin()+16,pat.begin()+31,0);
 pat[48]=(k==1||k==2)?1:k<=7?2:0;
 if(k>=10){pat[54]=2;pat[55]=38;pat[56]=44;}
 static const int arps[][8]={{0,4,7,12,0,4,7,12},{12,7,3,0,12,7,3,0},{0,12,4,12,7,12,4,12},{0,3,7,10,12,10,7,3},{0,7,2,9,4,11,5,12},{0,4,2,7,4,9,7,12},{0,7,11,4,12,7,4,11},{0,12,2,10,4,8,5,7}};
 static const char* rhythms[]={"9008007090080070","1000902010009020","0090008000900080","9020073090200580","9000208070090030","9031502390315032","9050080207008060","9007008009007008"};
 auto& rng=Random::getSystemRandom();
 for(int i=0;i<n;i++){
 float u=float(i)/n,t=float(i)/max(1,n-1),v=0;
 if(k==1)v=50-50*cosf(6.2831853f*u);
 else if(k==2)v=100-abs(200*u-100);
 else if(k==3||k==27)v=100*t;
 else if(k==4||k==26)v=100*(1-t);
 else if(k==5)v=u<.5?100:0;
 else if(k==6)v=rng.nextBool()?100:0;
 else if(k==7){v=i%2?rng.nextInt(71)+30:0;pat[48]=1;}
 else if(k>=40)v=(i*(k-39))%n<k-39?100:0;
 else if(k>=30){v=(rhythms[k-30][i%16]-'0')*100.f/9;if(k==35&&v<45)pat[31+i]=55;}
 else if(k>=28)v=(i%(k==28?4:3))==0?100:i%2?38:68;
 else if(k>=23)v=k==23?50:k==24?100:i%2?0:100;
 else if(k>=20)v=100-75.f*(i%(k-18))/(k-19);
 else v=15+85.f*arps[k-10][i%8]/12;
 pat[i]=v;}
 restore(pat);
 }
 void dice(bool full){
 saveEdit();auto& rng=Random::getSystemRandom();int n=f.v(base()+Length),forced=rng.nextInt(n);
 for(int i=0;i<n;i++)if(full||i==forced||rng.nextFloat()<.3f){
 int id=editBase()+i;float old=f.v(id),next=0;
 if(full)next=rng.nextInt(101);
 else{float delta=page==4?25.f:5.f+rng.nextFloat()*14;
 next=old+((old<delta||(old<=100-delta&&rng.nextBool()))?delta:-delta);}
 f.set(id,next);}
 }
 String shownTitle;
 unique_ptr<FileChooser> chooser;
 File folder=File::getSpecialLocation(File::userMusicDirectory).getChildFile("Phase Loom/Pulsefold");
 void clearHistory(){for(auto& h:undo)h.clear();for(auto& h:redo)h.clear();}
 void selectPreset(int k){clearHistory();f.load(k);repaint();}
 void browse(bool saving){
  if(!folder.isDirectory()&&folder.createDirectory().failed())
   folder=File::getSpecialLocation(File::userHomeDirectory);
  auto name=f.title();
  auto start=saving?folder.getChildFile((name.isEmpty()?String("My Sound"):name)+".pulsefold"):folder;
  chooser=make_unique<FileChooser>(saving?"Save Pulsefold preset":"Load Pulsefold preset",start,"*.pulsefold");
  int flags=FileBrowserComponent::canSelectFiles|(saving?
   FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting:FileBrowserComponent::openMode);
  chooser->launchAsync(flags,[safe=Component::SafePointer<Panel>(this),saving](const FileChooser& dialog){
   auto file=dialog.getResult();if(!safe||file==File{})return;
   if(saving&&!file.hasFileExtension("pulsefold")){
    file=file.getSiblingFile(file.getFileName()+".pulsefold");
    if(file.exists()){
     AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"Preset already exists","Select the existing file to replace it.");
     return;
    }
   }
   bool ok=saving?safe->f.saveSound(file):safe->f.loadSound(file);
   if(!ok){
    AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,saving?"Could not save preset":"Could not load preset",
     saving?"Choose a writable folder and try again.":"Choose a valid Pulsefold preset. Your current sound is unchanged.");
    return;
   }
   safe->folder=file.getParentDirectory();
   if(!saving)safe->clearHistory();
   safe->repaint();
  });
 }
 void mouseDown(const MouseEvent& e)override{
 active=-1;previous=-1;
 for(auto hit:hits)if(hit.first.contains(e.position)){
 int id=hit.second;
 if(id==503||id==504)browse(id==503);
 else if(id==630){matrix=!matrix;repaint();}
 else if(id>=Power&&id<Second){f.set(id,1-f.v(id));repaint();}
 else if(id==500||(id<500&&f.options[id].size())){
 PopupMenu m;auto& choices=id==500?patches:f.options[id];if(choices.size()==destinations){
 auto add=[&](PopupMenu& menu,int k){menu.addItem(k+1,targets[k],int(f.v(id))!=k,int(f.v(id))==k);};
 add(m,0);m.addSeparator();
 auto section=[&](String title,initializer_list<int> ids){m.addSectionHeader(title);for(int k:ids)add(m,k);};
 section("Filter + follower",{1,8,12,18});section("Dynamics + stereo",{2,3,4,9});m.addColumnBreak();
 section("Chorus",{5,13,14});section("Delay",{6,10,11});section("Reverb",{7,15,16});section("Output",{17});
 }else for(int i=0;i<choices.size();i++)m.addItem(i+1,choices[i],true,id==500?(f.title().isEmpty()&&i==f.preset.load()):i==int(f.v(id)));
 m.showMenuAsync(PopupMenu::Options().withTargetScreenArea(localAreaToGlobal(hit.first.toNearestInt())),[safe=Component::SafePointer<Panel>(this),id](int i){if(safe&&i){if(id==500)safe->selectPreset(i-1);else safe->f.set(id,i-1);}});}
 else if(id==501||id==502)selectPreset((f.preset+patches.size()+(id==501?-1:1))%patches.size());
 else if(id>=520&&id<=522)lane=id-520;
 else if(id>=530&&id<=533){saveEdit();int b=editBase(),n=f.v(base()+Length);float old[16];for(int i=0;i<n;i++)old[i]=f.v(b+i);
 for(int i=0;i<n;i++)f.set(b+i,id==533?neutral():id==532?Random::getSystemRandom().nextInt(101):old[(i+n+(id==530?1:-1))%n]);}
 else if(id>=570&&id<=573)tool=id-570;
 else if(id==630||id==574||id==575){saveEdit();for(int k=0;k<f.v(base()+Length)-1;k++)f.set(base()+Ties+k,id==574);}
 else if(id==576||id==577)history(id==577);
 else if(id==580)patterns(hit.first);
 else if(id>=581&&id<=586)page=id-581;
 else if(id==587)stacked=!stacked;
 else if(id==590||id==591)dice(id==591);
 else if(id>=610&&id<=615){lane=(id-610)/2;dice(id%2);}
 else if(id>=600&&id<=602){lane=id-600;active=540;saveEdit();mouseDrag(e);}
 else if(id>=550){
 int b=base();active=id;
 if(id==560)active=e.y>382?552:(e.x<710+2.5f*(f.v(b+A)+.5f*f.v(b+H))?550:551);
 float sum=max(100.f,f.v(b+A)+f.v(b+H)+f.v(b+R));
 origin=f.v(b+A)*100/sum;held=(f.v(b+A)+f.v(b+H))*100/sum;endPoint=(sum==100?f.v(b+A)+f.v(b+H)+f.v(b+R):100);
 for(int j=0;j<3;j++)f.p[b+A+j]->beginChangeGesture();
 mouseDrag(e);}
 else if(id==540||id==541||id==510){active=id;if(id!=510)saveEdit();if(id==510)for(int j:{X,Y})f.p[j]->beginChangeGesture();mouseDrag(e);}
 
 else {auto q=f.p[id];active=id;origin=q->convertTo0to1(f.v(id));q->beginChangeGesture();if(e.getNumberOfClicks()==2)q->setValueNotifyingHost(static_cast<AudioProcessorParameter*>(q)->getDefaultValue());}
 break;}}
 void mouseDrag(const MouseEvent& e)override{
 if(active>=550){
 float t=unit((e.x-710)/250.f)*100;
 float a=active==550?t:origin,h=active==551?max(a,t):max(a,held),r=active==552?max(h,t):max(h,endPoint);
 float vals[]={a,h-a,r-h};
 for(int j=0;j<3;j++)f.p[base()+A+j]->setValueNotifyingHost(vals[j]*.01f);
 }else if(active==540||active==541)stroke(stacked?30+(e.x-86)*940.f/804:e.x,stacked?495+(e.y-492-61*lane)*148.f/55:e.y,e.mods.isRightButtonDown());
 else if(active==510){f.p[X]->setValueNotifyingHost(unit((e.x-776)/190.f));f.p[Y]->setValueNotifyingHost(unit((200-e.y)/114.f));}
 else if(active>=0)f.p[active]->setValueNotifyingHost(unit(origin-e.getDistanceFromDragStartY()/(e.mods.isShiftDown()?700.f:145.f)));}
 void mouseUp(const MouseEvent&)override{if(active>=550){for(int j=0;j<3;j++)f.p[base()+A+j]->endChangeGesture();}else if(active==510)for(int j:{X,Y})f.p[j]->endChangeGesture();else if(active>=0&&active<500)f.p[active]->endChangeGesture();active=-1;}
};
AudioProcessorEditor* Pulse::createEditor(){return new Panel(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Pulse();}
