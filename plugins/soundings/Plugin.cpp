#include <juce_audio_processors/juce_audio_processors.h>
#include "BinaryData.h"
using namespace juce;
struct Spec{const char* name;double lo,hi;const char* unit;};
#if VERB
#include "MoonHall.h"
#else
#include "TideEcho.h"
#endif
constexpr int N=std::size(specs);
using State=AudioProcessorValueTreeState;
State::ParameterLayout layout(){
 State::ParameterLayout l;
 for(int i=0;i<N;i++){
 auto s=specs[i];ParameterID id{s.name,1};
 if(i>=10)l.add(std::make_unique<AudioParameterChoice>(id,s.name,choices[i-10],int(bank[0][i])));
 else l.add(std::make_unique<AudioParameterFloat>(id,s.name,NormalisableRange<float>(s.lo,s.hi,i==1&&VERB?.01f:1.f,(i==1||i==4||i==5)?.5f:1.f),bank[0][i],AudioParameterFloatAttributes().withLabel(s.unit)));
 }return l;
}
struct DelayLineData{
 std::vector<float>b;int w=0;
 void init(int n){b.assign(n+8,0);w=0;}
 float read(float d){float p=w-jlimit(1.f,float(b.size()-2),d);if(p<0)p+=b.size();int k=int(p)%b.size();return b[k]+(p-int(p))*(b[(k+1)%b.size()]-b[k]);}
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
 double getTailLengthSeconds()const override{return VERB?30:180;}
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}void setCurrentProgram(int)override{}const String getProgramName(int)override{return {};}void changeProgramName(int,const String&)override{}
 void recall(int k){preset=k;for(int i=lock?1:0;i<N;i++){auto*p=state.getParameter(specs[i].name);p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(bank[k][i]));p->endChangeGesture();}}
 void getStateInformation(MemoryBlock&m)override{auto t=state.copyState();t.setProperty("index",preset.load(),nullptr);t.setProperty("hold",lock.load(),nullptr);copyXmlToBinary(*t.createXml(),m);}
 void setStateInformation(const void*d,int n)override{if(auto x=getXmlFromBinary(d,n))if(x->hasTagName(JucePlugin_Name)){auto t=ValueTree::fromXml(*x);preset=jlimit(0,9,int(t["index"]));lock=bool(t["hold"]);state.replaceState(t);}}
 bool hasEditor()const override{return true;}AudioProcessorEditor*createEditor()override;
 DelayLineData delay[2],tank[8],diff[8];float sr,phase,env,hp[2],lp[2],damp[8],a[10],timing;bool fresh;
 void releaseResources()override{}
 void prepareToPlay(double rate,int)override{sr=rate;for(auto&l:delay)l.init(sr*(VERB?.26:4.1));for(auto&l:tank)l.init(sr*.21);for(auto&l:diff)l.init(sr*.025);reset();}
 void reset()override{phase=env=0;fresh=true;for(auto&v:hp)v=0;for(auto&v:lp)v=0;for(auto&v:damp)v=0;for(auto group:{delay,tank,diff})for(int i=0;i<(group==delay?2:8);i++)std::fill(group[i].b.begin(),group[i].b.end(),0);}
 void processBlock(AudioBuffer<float>&b,MidiBuffer&)override{
 ScopedNoDenormals guard;float p[N];for(int i=0;i<N;i++)p[i]=param[i]->load();
 int mode=p[10],color=p[11];float time=p[1];
#if !VERB
 float bpm=120;if(auto*h=getPlayHead())if(auto pos=h->getPosition())if(auto tempo=pos->getBpm())bpm=*tempo;
 float beats[]={0,.25f,1.f/3,.5f,.75f,1,1.5f,2};
 if(p[12])time=60000*beats[int(p[12])]/jmax(20.f,bpm);
#endif
 float s=1-expf(-70/sr),rel=expf(-6/sr),mx[2]={};
 float low=1-expf(-6.283185f*p[4]/sr),high=1-expf(-6.283185f*jmin(p[5],color==2?20000.f:VERB?(color?11700.f:7200.f):(color?4100.f:9300.f))/sr);
 if(fresh){std::copy(p,p+10,a);timing=time;fresh=false;}
 int ch=b.getNumChannels();if(!ch)return;
 for(int n=0;n<b.getNumSamples();n++){
 for(int i=0;i<10;i++)a[i]+=s*(p[i]-a[i]);
 timing+=s*(time-timing);float x[]={b.getSample(0,n),b.getSample(ch-1,n)},y[2]={};
 env=jmax(env*rel,jmax(abs(x[0]),abs(x[1])));
 phase+=6.283185f*(VERB?.31f:.53f)/sr;if(phase>6.283185f)phase-=6.283185f;
 auto filter=[&](float u,int c){hp[c]+=low*(u-hp[c]);lp[c]+=high*(u-hp[c]-lp[c]);return lp[c];};
#if VERB
 for(int c=0;c<2;c++){
 delay[c].put(filter(x[c],c));float u=delay[c].read(1+sr*.001f*a[3]);
 if(color!=2)u=tanhf(u*(color?1.1f:2.f))/(color?1.1f:1.8f);
 for(int j=0;j<4;j++){auto&l=diff[4*c+j];float g=.24f+.0052f*a[6],z=l.read(sr*.001f*(3.71f+3.32f*j+c*.81f)*(mode==2?.56f:1.f));l.put(u+g*z);u=z-g*(u+g*z);}
 x[c]=u;}
 float t[8],sum=0,len[8];constexpr float ms[]={29.7,34.9,39.3,43.7,51.1,57.7,63.1,71.9};
 float scale=(.36f+.012f*a[2])*(mode==1?.57f:mode==2?.39f:mode==3?1.64f:1.f);
 for(int j=0;j<8;j++){
 len[j]=ms[j]*scale*.001f;
 float z=tank[j].read(sr*(len[j]+.000012f*a[7]*sinf(phase+j*2.39f)));
 damp[j]+=high*(z-damp[j]);sum+=(t[j]=damp[j]);
 y[j%2]+=(j&2?-1:1)*z*.38f;}
 for(int j=0;j<8;j++)tank[j].put((j&4?-.55f:.55f)*x[j%2]+(t[(j+3)%8]-.25f*sum)*expf(-6.90776f*len[j]/a[1]));
#else
 float fb=jmin(.965f,a[2]*.01f);
 for(int c=0;c<2;c++){
 float d=sr*.001f*(timing*(1+a[3]*.01f)*(mode==2&&c?.75f:1.f)+a[7]*.025f*(sinf(phase+c*1.7f)+.09f*sinf(phase*11+c)));
 float z=delay[c].read(d);if(mode==3)z=.55f*z+.27f*delay[c].read(d*.5f)+.18f*delay[c].read(d*(c?.75f:.3333f));
 y[c]=filter(z,c);}
 for(int c=0;c<2;c++){float u=(mode==1?(c?0:.5f*(x[0]+x[1])):x[c])+fb*y[mode==1?1-c:c];
 float drive=(color==2?0.f:color?.85f:.48f)+a[6]*.038f;
 delay[c].put(drive>.001f?tanhf(u*drive)/drive:u);}
#endif
 float mid=.5f*(y[0]+y[1]),mix=a[0]*.01f;
 for(int c=0;c<ch;c++){float wet=mid+(ch==1?0:(y[c]-mid)*a[8]*.01f);float out=(1-mix)*b.getSample(c,n)+mix*wet/(1+env*.14f*a[9]);mx[c]=jmax(mx[c],abs(out));b.setSample(c,n,out);}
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
 Slider knob[10];ComboBox menu[3],program;TextButton prev{"<"},next{">"},hold{"MIX LOCK"};
 std::unique_ptr<State::SliderAttachment> sa[10];std::unique_ptr<State::ComboBoxAttachment>ca[3];
 Panel(Fx&fx):AudioProcessorEditor(fx),f(fx){
 setLookAndFeel(&skin);setSize(940,426);setResizable(true,true);getConstrainer()->setFixedAspectRatio(940./426);setResizeLimits(705,320,1410,639);
 for(int i=0;i<10;i++){auto&k=knob[i];addAndMakeVisible(k);k.setName(specs[i].name);k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);k.setTextBoxStyle(Slider::TextBoxBelow,false,100,21);
 sa[i]=std::make_unique<State::SliderAttachment>(f.state,specs[i].name,k);
 k.textFromValueFunction=[i](double v){return String(v,i==1&&VERB?2:0)+specs[i].unit;};k.updateText();
 int cx=i<2?(i?122:818):293+(i-2)%4*118,cy=i<2?228:159+(i-2)/4*130;
 int r=i<2?86:41;k.setBounds(cx-jmax(54,r),cy-r,2*jmax(54,r),2*r+21);}
 if(!VERB)knob[1].onDragStart=[this]{menu[2].setSelectedId(1,sendNotificationSync);};
 for(int i=0;i<N-10;i++){addAndMakeVisible(menu[i]);menu[i].addItemList(choices[i],1);menu[i].setBounds(28+i*169,380,153,29);ca[i]=std::make_unique<State::ComboBoxAttachment>(f.state,specs[i+10].name,menu[i]);}
 for(auto*c:std::initializer_list<Component*>{&prev,&next,&program,&hold})addAndMakeVisible(c);
 program.addItemList(titles,1);program.setBounds(278,30,224,34);prev.setBounds(239,30,34,34);next.setBounds(507,30,34,34);hold.setBounds(761,380,114,29);hold.setClickingTogglesState(true);
 hold.onClick=[this]{f.lock=hold.getToggleState();};program.onChange=[this]{f.recall(program.getSelectedItemIndex());};prev.onClick=[this]{f.recall((f.preset+9)%10);};next.onClick=[this]{f.recall((f.preset+1)%10);};timerCallback();startTimerHz(25);}
 ~Panel(){setLookAndFeel(nullptr);}
 void timerCallback()override{program.setSelectedId(f.preset+1,dontSendNotification);hold.setToggleState(f.lock,dontSendNotification);repaint(550,14,360,70);
#if !VERB
 bool free=f.param[12]->load()==0;knob[1].setAlpha(free?1.f:.58f);repaint(0,96,230,48);
#endif
 }
 void resized()override{float scale=getWidth()/940.f;for(auto*c:getChildren())if(!dynamic_cast<ResizableCornerComponent*>(c))c->setTransform(AffineTransform::scale(scale));}
 void paint(Graphics&g)override{
 g.addTransform(AffineTransform::scale(getWidth()/940.f));g.drawImage(metal,0,0,940,426,0,0,metal.getWidth(),metal.getHeight());
 g.setColour(ink);g.fillRoundedRectangle(222,14,690,66,5);
 g.setColour(paper);g.setFont(FontOptions(28,Font::bold));g.drawText(JucePlugin_Name,28,18,190,34,Justification::left);
 g.setFont(FontOptions(12,Font::bold));g.drawText(VERB?"MH-08    STEREO REVERB":"TE-04    STEREO DELAY",30,51,190,19,Justification::left);
 for(int i=0;i<10;i++){int cx=i<2?(i?122:818):293+(i-2)%4*118;
 String label=String(specs[i].name).toUpperCase();
#if !VERB
 if(i==1&&f.param[12]->load()>0)label="SYNC   /   "+choices[2][int(f.param[12]->load())]+"   |   DRAG FOR MS";
#endif
 g.drawText(label,cx-100,i<2?114:96+(i-2)/4*130,200,20,Justification::centred);}
 g.setColour(Colour(0xff939392));g.drawHorizontalLine(88,28,912);g.drawHorizontalLine(365,28,912);
 g.setColour(glow);g.setFont(FontOptions("Menlo",11,Font::plain));g.drawText("-48       -36       -24       -12        0",586,20,320,16,Justification::left);
 for(int c=0;c<2;c++){g.drawText(c?"R":"L",563,36+c*15,20,14,Justification::centred);
 float db=Decibels::gainToDecibels(f.peak[c].load());
 for(int i=0;i<48;i++){auto col=i>=44?Colour(0xffff8961):glow;bool on=db>=i-48;g.setColour(col.withAlpha(on?.96f:.1f));g.fillRect(588+i*6,39+c*15,4,9);if(on){g.setColour(col.withAlpha(.13f));g.fillRect(586+i*6,37+c*15,8,13);}}}
 g.setColour(Colour(0xffffae66));g.drawText("S O U N D I N G S",540,380,174,29,Justification::centred);}
};
AudioProcessorEditor*Fx::createEditor(){return new Panel(*this);}
