#include <juce_audio_processors/juce_audio_processors.h>
#include "BinaryData.h"
using namespace juce;
struct Spec{const char* name;double lo,hi;const char* unit;};
#include "StillRoom.h"
constexpr int N=std::size(specs);
using State=AudioProcessorValueTreeState;
State::ParameterLayout layout(){
 State::ParameterLayout l;
 for(int i=0;i<N;i++){
 auto s=specs[i];ParameterID id{s.name,1};
 if(i>=10&&i<16)l.add(std::make_unique<AudioParameterChoice>(id,s.name,choices[i-10],int(bank[0][i])));
 else l.add(std::make_unique<AudioParameterFloat>(id,s.name,NormalisableRange<float>(s.lo,s.hi,(i==1&&VERB)||(i==17&&VERB)||i==19?.01f:1.f,(i==1||i==4||i==5)?.5f:1.f),bank[0][i],AudioParameterFloatAttributes().withLabel(s.unit)));
 }return l;
}
struct DelayLineData{
 std::vector<float>b;int w=0;
 void init(int n){b.assign(n+8,0);w=0;}
 float read(float d){
 d=jlimit(1.f,float(b.size()-2),d);
 const int whole=int(d);int k=w-whole;if(k<0)k+=int(b.size());
 return b[k]+(d-whole)*(b[k==0?int(b.size())-1:k-1]-b[k]);}
 void put(float x){b[w]=x;if(++w==b.size())w=0;}
};
struct Fx:AudioProcessor{
 State state{*this,nullptr,JucePlugin_Name,layout()};
 std::atomic<float>*param[N];std::atomic<float>peak[2]{};std::atomic<int>preset{0};std::atomic<bool>lock{false};
 Fx():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true)){
 for(int i=0;i<N;i++)param[i]=state.getRawParameterValue(specs[i].name);}
 bool isBusesLayoutSupported(const BusesLayout& b)const override{return b.getMainInputChannelSet()==b.getMainOutputChannelSet()&&(b.getMainInputChannelSet()==AudioChannelSet::stereo()||b.getMainInputChannelSet()==AudioChannelSet::mono());}
 const String getName()const override{return JucePlugin_Name;}
 bool acceptsMidi()const override{return false;}bool producesMidi()const override{return false;}bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return 90;}
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}void setCurrentProgram(int)override{}const String getProgramName(int)override{return {};}void changeProgramName(int,const String&)override{}
 void recall(int k){preset=k;for(int i=lock?1:0;i<N;i++){auto*p=state.getParameter(specs[i].name);p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(bank[k][i]));p->endChangeGesture();}}
 void getStateInformation(MemoryBlock&m)override{auto t=state.copyState();t.setProperty("index",preset.load(),nullptr);t.setProperty("hold",lock.load(),nullptr);copyXmlToBinary(*t.createXml(),m);}
 void setStateInformation(const void*d,int n)override{if(auto x=getXmlFromBinary(d,n))if(x->hasTagName(JucePlugin_Name)){auto t=ValueTree::fromXml(*x);preset=jlimit(0,15,int(t["index"]));lock=bool(t["hold"]);state.replaceState(t);}}
 bool hasEditor()const override{return true;}AudioProcessorEditor*createEditor()override;
 DelayLineData delay[2],tank[16],diff[8],scatter[16];
 float sr,env,hp[2],lp[2],a[N];bool fresh;
 void releaseResources()override{}
 void prepareToPlay(double rate,int)override{sr=rate;
 for(auto&l:delay)l.init(sr*4.2);for(auto&l:tank)l.init(sr*.15);
 for(auto&l:diff)l.init(sr*.01);for(auto&l:scatter)l.init(sr*.006);reset();}
 void reset()override{env=0;hold=0;pulse=0;fresh=true;
 for(auto&l:bass)l={};for(auto&l:treble)l={};for(auto&l:band)l={};
 for(auto&v:hp)v=0;for(auto&v:lp)v=0;
 auto clear=[](auto& group){for(auto&l:group){l.w=0;std::fill(l.b.begin(),l.b.end(),0);}};
 clear(delay);clear(tank);clear(diff);clear(scatter);}
 struct Pole{
 float z=0;
 float run(float x,float a){float v=(x-z)*a;z+=2*v;return z-v;}
 };
 Pole bass[16],treble[16],band[2];float gate=0;int hold=0;
 double pulse=0;
 static float coef(float hz,float sr){float t=tanf(3.14159265f*jmin(.45f,hz/sr));return t/(1+t);}
 void processBlock(AudioBuffer<float>&b,MidiBuffer&)override{
 ScopedNoDenormals guard;float p[N];for(int i=0;i<N;i++)p[i]=param[i]->load();
 int mode=p[10],color=p[11],gm=p[13];float time=p[1];
 double bpm=120,ppq=0;bool follow=false;
 if(auto*h=getPlayHead())if(auto pos=h->getPosition()){
 if(auto tempo=pos->getBpm())bpm=jlimit(20.,500.,*tempo);
 if(auto posn=pos->getPpqPosition()){ppq=*posn;follow=pos->getIsPlaying();}}
 double beats[]={0,.125,.25,1./3,.5,.75,1,1.5,2,4,8};
 auto ms=[&](int id,float fallback){return p[id]?float(60000*beats[int(p[id])]/bpm):fallback;};
 float pred=ms(12,p[3]);if(!VERB)time=ms(12,time);
 int holdSamples=int(.001*sr*ms(14,p[25]));
 double period=.001*sr*ms(15,p[30]);
 if(follow&&p[15]){pulse=ppq/beats[int(p[15])];pulse-=floor(pulse);}
 float threshold=Decibels::decibelsToGain(p[24]),attack=1-expf(-4605/(sr*p[26])),release=1-expf(-4605/(sr*p[27]));
 float s=1-expf(-70/sr),rel=expf(-6/sr),mx[2]={};
 float low=1-expf(-6.283185f*p[4]/sr),high=1-expf(-6.283185f*p[5]/sr);
 // Two independent arrivals into a static 16-line scattering network.
 const float dist=p[7]*.01f;
 float lo=coef(p[16],sr),hi=coef(p[18],sr);
 float air=coef(jmin(color==0?20000.f:color==1?13500.f:10500.f,20000.f*powf(.15f,dist)),sr);
 const float shape[]={.46f,.83f,1.12f,1.54f};
 float scale=shape[mode]*(.35f+.01f*p[2]);
 int lengths[16],ap[16];float midGain[16],bassGain[16],topRatio[16];
 const float lens[]={19.73,31.19,47.23,23.41,40.91,54.43,27.37,65.17,36.53,57.83,21.31,43.67,32.87,60.53,50.11,38.29};
 for(int i=0;i<16;i++){
  lengths[i]=int(sr*.001f*scale*lens[i])|1;
  ap[i]=int(sr*.001f*(1.07f+.213f*((i*7)%16)))|1;
  float exponent=-6.907755f*(lengths[i]+ap[i])/(sr*p[1]);
  midGain[i]=expf(exponent);bassGain[i]=expf(exponent/p[17]);
  topRatio[i]=expf(exponent*(1/p[19]-1));
 }
 float arrival=1+sr*.001f*p[21]*(1-.8f*dist);
 float onset=1+sr*.001f*pred*(1-.65f*dist);
 float taps[]={0,2.61,5.83,9.19,14.73,21.31,29.93,41.57};
 float weights[]={.54f,-.39f,.32f,.29f,-.24f,.19f,-.15f,.1f};
 if(fresh){std::copy(p,p+N,a);fresh=false;gate=gm?0:1;}
 int ch=b.getNumChannels();if(!ch)return;
 for(int n=0;n<b.getNumSamples();n++){
 for(int i=0;i<N;i++)a[i]+=s*(p[i]-a[i]);
 float freeze=a[23];if(freeze>.9999f)freeze=1;
 float x[]={b.getSample(0,n),b.getSample(ch-1,n)},y[2]={},late[2]={};
 float input=jmax(abs(x[0]),abs(x[1]));env=jmax(env*rel,input);
 for(int c=0;c<2;c++){
  hp[c]+=low*(x[c]-hp[c]);lp[c]+=high*(x[c]-hp[c]-lp[c]);
  float u=band[c].run(lp[c],air);
  if(color==1)u=tanhf(u*1.8f)/1.8f;
  if(color==2){float q=sqrtf(abs(u));q=roundf(q*2047)/2047;u=copysignf(q*q,u);}
  delay[c].put(u);
 }
 for(int c=0;c<2;c++){
  for(int j=0;j<8;j++){
   float dt=sr*.001f*scale*(taps[j]+(j?c*.23f*j:0));
   y[c]+=weights[j]*delay[c^(j%3==1)].read(arrival+dt);
  }
  y[c]*=a[31]*.01f*(1-.54f*dist)*(1-freeze);
  float u=delay[c].read(onset);
  float dry=u;
  for(int k=0;k<4;k++){
   auto& l=diff[c*4+k];float z=l.read(int(sr*(.0013f+.00217f*k+.00031f*c)));
   float g=.58f;l.put(u+g*z);u=z-g*(u+g*z);
  }
  x[c]=(dry+(u-dry)*a[6]*.01f)*(1-freeze)*.36f;
 }
 float t[16];
 for(int i=0;i<16;i++){
  float z=tank[i].read(lengths[i]);
  float g=.0069f*a[20],v=scatter[i].read(ap[i]);scatter[i].put(z+g*v);
  z=v-g*(z+g*v);
  late[i&1]+=(i&4?-z:z)*.42f;
  float u=midGain[i]*z+(bassGain[i]-midGain[i])*bass[i].run(z,lo);
  float l=treble[i].run(u,hi);
  float feedback=l+(u-l)*topRatio[i];
  t[i]=feedback+(z-feedback)*freeze;
 }
 // Orthogonal butterfly. The permutation avoids short self-return paths.
 for(int step=1;step<16;step*=2)for(int j=0;j<16;j+=2*step)
  for(int k=j;k<j+step;k++){float r=t[k],v=t[k+step];t[k]=r+v;t[k+step]=r-v;}
 for(int i=0;i<16;i++)tank[i].put(.25f*t[(5*i+3)&15]+(i&2?-1:1)*x[i&1]);
 for(int c=0;c<2;c++)y[c]+=late[c]*a[22]*.01f*(.84f+.52f*dist);
 bool open=gm==0;
 if(gm==1||gm==2){
 float detector=gm==1?input:jmax(abs(y[0]),abs(y[1]));
 if(detector>=threshold)hold=holdSamples;
 open=hold>0;if(hold>0)--hold;}
 if(gm==3){double position=pulse-a[29]*.01;position-=floor(position);open=position*period<holdSamples;}
 pulse+=1/period;if(pulse>=1)pulse-=1;
 gate+=(open?attack:release)*((open?1.f:0.f)-gate);
 float mid=.5f*(y[0]+y[1]),mix=a[0]*.01f;
 for(int c=0;c<ch;c++){float wet=mid+(ch==1?0:(y[c]-mid)*a[8]*.01f);float out=(1-mix)*b.getSample(c,n)+mix*wet*(1-(1-gate)*a[28]*.01f)/(1+env*.14f*a[9]);mx[c]=jmax(mx[c],abs(out));b.setSample(c,n,out);}
 }for(int c=0;c<2;c++)peak[c]=jmax(mx[c%ch],peak[c].load()*expf(-10*b.getNumSamples()/sr));
 }
};
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Fx;}
Colour glow(VERB?0xffa2f9ca:0xff77f9ff),ink(0xff080e0f),paper(0xffeeeae1);
struct Skin:LookAndFeel_V4{
 Skin(){setColour(ComboBox::backgroundColourId,ink);setColour(ComboBox::textColourId,glow);setColour(ComboBox::outlineColourId,Colour(0xff515759));setColour(TextButton::buttonColourId,Colour(0xff333539));setColour(TextButton::buttonOnColourId,Colour(0xff247569));setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);setColour(Slider::textBoxTextColourId,glow);}
 Font getComboBoxFont(ComboBox&)override{return Font(FontOptions("Menlo",14,Font::plain));}
 void drawRotarySlider(Graphics&g,int x,int y,int w,int h,float pos,float start,float end,Slider&s)override{
 float u=x+w*.5f,v=y+h*.5f,r=jmin(w,h)*.5f-9;
 for(int i=0;i<=20;i++){float t=start+(end-start)*i/20;g.setColour(i%5?Colour(0xff888888):paper);g.drawLine(u+sin(t)*(r+4),v-cos(t)*(r+4),u+sin(t)*(r+(i%5?6:9)),v-cos(t)*(r+(i%5?6:9)),1);}
 auto disk=[&](float a,float dy){g.fillEllipse(u-a,v-a+dy,a*2,a*2);};
 g.setColour(Colours::black.withAlpha(.68f));disk(r+2,3);disk(r+1,1);
 ColourGradient edge(paper,u,v-r,Colours::black,u,v+r,false);edge.addColour(.35,Colours::grey);edge.addColour(.72,ink);g.setGradientFill(edge);disk(r,0);
 bool big=r>50;
 ColourGradient cap(Colour(big?0xffe5e3da:0xff666869),u-r*.6f,v-r,Colour(big?0xff898988:0xff222426),u+r*.45f,v+r,false);cap.addColour(.54,Colour(big?0xffb9b9b7:0xff424446));g.setGradientFill(cap);disk(r-3,-1);
 g.setColour(Colours::black.withAlpha(.07f));for(float k=4;k<r-4;k+=1.6f)g.drawEllipse(u-k,v-k-1,k*2,k*2,.55f);
 float t=start+pos*(end-start);g.setColour(big?ink:paper);g.drawLine(u+sin(t)*r*.52,v-cos(t)*r*.52-1,u+sin(t)*(r-3),v-cos(t)*(r-3)-1,3);
 }
};
struct Panel:AudioProcessorEditor,Timer{
 Skin skin;Fx&f;Image metal=ImageCache::getFromMemory(BinaryData::metal_png,BinaryData::metal_pngSize);
 Slider knob[N];ComboBox menu[6],program;TextButton prev{"<"},next{">"},hold{"MIX LOCK"};
 std::unique_ptr<State::SliderAttachment> sa[N];std::unique_ptr<State::ComboBoxAttachment>ca[6];
 TextButton ice{"FREEZE"};std::unique_ptr<State::ButtonAttachment> iceLink;TextButton tab[3];int page=0;
 int mapped(int i){return i==9?31:i==31?9:i;}
 bool visible(int i){if(i==23)return false;i=mapped(i);return i<2||(page==0?i<10:i>=8+8*page&&i<16+8*page);}
 int slot(int i){i=mapped(i);return i<10?i-2:(i-16)%8;}
 void showPage(int p){page=p;for(int i=0;i<3;i++)tab[i].setToggleState(i==page,dontSendNotification);
 for(int i=0;i<N;i++)knob[i].setVisible(visible(i));for(int i=0;i<6;i++)menu[i].setVisible((i>=3)==(page==2));repaint();}
 Panel(Fx&fx):AudioProcessorEditor(fx),f(fx){
 setLookAndFeel(&skin);setSize(940,474);setResizable(true,true);getConstrainer()->setFixedAspectRatio(940./474);setResizeLimits(705,356,1410,711);
 for(int i=0;i<N;i++){if(i>=10&&i<16)continue;auto&k=knob[i];addAndMakeVisible(k);k.setName(specs[i].name);k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);k.setTextBoxStyle(Slider::TextBoxBelow,false,100,21);
 sa[i]=std::make_unique<State::SliderAttachment>(f.state,specs[i].name,k);
 k.textFromValueFunction=[i](double v){return String(v,(i==1&&VERB)||(i==17&&VERB)||i==19?2:0)+specs[i].unit;};k.updateText();
 int cx=i<2?(i?122:818):293+slot(i)%4*118,cy=i<2?228:159+slot(i)/4*130;
 int r=i<2?86:41;k.setBounds(cx-jmax(54,r),cy-r,2*jmax(54,r),2*r+21);}
 knob[VERB?3:1].onDragStart=[this]{menu[2].setSelectedId(1,sendNotificationSync);};
 for(int i=0;i<6;i++){addAndMakeVisible(menu[i]);menu[i].addItemList(choices[i],1);menu[i].setBounds(28+i%3*163,406,147,32);ca[i]=std::make_unique<State::ComboBoxAttachment>(f.state,specs[i+10].name,menu[i]);}
 for(auto*c:std::initializer_list<Component*>{&prev,&next,&program,&hold})addAndMakeVisible(c);
 program.addItemList(titles,1);program.setBounds(278,30,224,34);prev.setBounds(239,30,34,34);next.setBounds(507,30,34,34);hold.setBounds(754,406,135,32);hold.setClickingTogglesState(true);
 hold.onClick=[this]{f.lock=hold.getToggleState();};program.onChange=[this]{f.recall(program.getSelectedItemIndex());};prev.onClick=[this]{f.recall((f.preset+15)%16);};next.onClick=[this]{f.recall((f.preset+1)%16);};for(int i=0;i<3;i++){auto&t=tab[i];addAndMakeVisible(t);t.setButtonText(i==0?"MAIN":i==1?"TONE":"GATE");t.setBounds(523+72*i,406,68,32);t.onClick=[this,i]{showPage(i);};}
 knob[25].onDragStart=[this]{menu[4].setSelectedId(1,sendNotificationSync);};knob[30].onDragStart=[this]{menu[5].setSelectedId(1,sendNotificationSync);};addAndMakeVisible(ice);ice.setBounds(28,86,112,26);ice.setClickingTogglesState(true);
 iceLink=std::make_unique<State::ButtonAttachment>(f.state,"Freeze",ice);showPage(0);timerCallback();startTimerHz(25);}
 ~Panel(){setLookAndFeel(nullptr);}
 void timerCallback()override{program.setSelectedId(f.preset+1,dontSendNotification);hold.setToggleState(f.lock,dontSendNotification);repaint(550,14,360,70);if(page==1)repaint(590,230,114,116);repaint(744,375,175,30);
 for(int i:{VERB?3:1,25,30}){int id=i==25?14:i==30?15:12;float alpha=f.param[id]->load()>0?.55f:1.f;if(knob[i].getAlpha()!=alpha){knob[i].setAlpha(alpha);repaint();}}
#if !VERB
 bool free=f.param[12]->load()==0;knob[1].setAlpha(free?1.f:.58f);repaint(0,96,230,48);
#endif
 }
 void resized()override{float scale=getWidth()/940.f;for(auto*c:getChildren())if(!dynamic_cast<ResizableCornerComponent*>(c))c->setTransform(AffineTransform::scale(scale));}
 void paint(Graphics&g)override{
 g.addTransform(AffineTransform::scale(getWidth()/940.f));g.drawImage(metal,0,0,940,474,0,0,metal.getWidth(),metal.getHeight());
 g.setColour(ink);g.fillRoundedRectangle(222,14,690,66,5);
 g.setColour(paper);g.setFont(FontOptions(28,Font::bold));g.drawText("StillRoom",28,18,190,34,Justification::left);
 g.setFont(FontOptions(12,Font::bold));g.drawText("SR-16     ROOM SIMULATOR",30,51,190,19,Justification::left);
 for(int i=0;i<N;i++){if(!visible(i))continue;int cx=i<2?(i?122:818):293+slot(i)%4*118;
 String label=String(specs[i].name).toUpperCase();
#if !VERB
 if(i==1&&f.param[12]->load()>0)label="SYNC   /   "+choices[2][int(f.param[12]->load())]+"   |   DRAG FOR MS";
#endif
 if((i==25&&f.param[14]->load())||(i==30&&f.param[15]->load())||(VERB&&i==3&&f.param[12]->load()))label+=" (SYNC)";
 g.drawText(label,cx-100,i<2?114:96+slot(i)/4*130,200,20,Justification::centred);}
 g.setColour(Colour(0xff939392));g.drawHorizontalLine(88,156,912);g.drawHorizontalLine(365,28,912);
 g.setColour(glow);g.setFont(FontOptions("Menlo",11,Font::plain));for(int k=0;k<5;k++)g.drawText(String(k*12-48),572+k*71,20,36,16,Justification::centred);
 for(int c=0;c<2;c++){g.drawText(c?"R":"L",563,36+c*15,20,14,Justification::centred);
 float db=Decibels::gainToDecibels(f.peak[c].load());
 for(int i=0;i<48;i++){auto col=i>=44?Colour(0xffff8961):glow;bool on=db>=i-48;g.setColour(col.withAlpha(on?.96f:.1f));g.fillRect(588+i*6,39+c*15,4,9);if(on){g.setColour(col.withAlpha(.13f));g.fillRect(586+i*6,37+c*15,8,13);}}}
 if(page==1){
 g.setColour(ink);g.fillRoundedRectangle(590,230,114,116,5);g.setColour(glow);
 g.drawText("DECAY / s",590,235,114,17,Justification::centred);
 for(int j=0;j<3;j++){
 float v=f.param[1]->load()*(j==1?1.f:f.param[j==0?17:19]->load());
 g.drawText(String(j==0?"LO  ":j==1?"MID ":"HI  ")+String(v,2),591,256+j*27,112,15,Justification::centred);
 g.fillRect(604,273+27*j,int(85*log1pf(v)/logf(65.f)),3);}
 }
 g.setColour(Colour(0xffffae66));
 for(int i=0;i<3;i++)g.drawText(String(specs[10+i+(page==2?3:0)].name).toUpperCase(),28+i*163,381,147,20,Justification::centred);
 g.drawText("S O U N D I N G S     /     E D I T",523,381,212,20,Justification::centred);
 g.drawText(f.param[13]->load()>0?"GATE ACTIVE":"GATE OFF",754,381,135,20,Justification::centred);}
};
AudioProcessorEditor*Fx::createEditor(){return new Panel(*this);}
