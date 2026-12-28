#include <juce_audio_processors/juce_audio_processors.h>
#include "BinaryData.h"
using namespace juce;
struct Spec{const char* name;double lo,hi;const char* unit;};
#if VERB
#include "MoonHallII.h"
#else
#include "TideEchoII.h"
#endif
constexpr int N=std::size(specs);
using State=AudioProcessorValueTreeState;
State::ParameterLayout layout(){
 State::ParameterLayout l;
 for(int i=0;i<N;i++){
 auto s=specs[i];ParameterID id{s.name,1};
 if(i>=10&&i<16)l.add(std::make_unique<AudioParameterChoice>(id,s.name,choices[i-10],int(bank[0][i])));
 else l.add(std::make_unique<AudioParameterFloat>(id,s.name,NormalisableRange<float>(s.lo,s.hi,(i==1&&VERB)||(i==17&&VERB)||i==21?.01f:1.f,(i==1||i==4||i==5)?.5f:1.f),bank[0][i],AudioParameterFloatAttributes().withLabel(s.unit)));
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
 double getTailLengthSeconds()const override{return VERB?55:1200;}
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}void setCurrentProgram(int)override{}const String getProgramName(int)override{return {};}void changeProgramName(int,const String&)override{}
 void recall(int k){preset=k;for(int i=lock?1:0;i<N;i++){auto*p=state.getParameter(specs[i].name);p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(bank[k][i]));p->endChangeGesture();}}
 void getStateInformation(MemoryBlock&m)override{auto t=state.copyState();t.setProperty("index",preset.load(),nullptr);t.setProperty("hold",lock.load(),nullptr);copyXmlToBinary(*t.createXml(),m);}
 void setStateInformation(const void*d,int n)override{if(auto x=getXmlFromBinary(d,n))if(x->hasTagName(JucePlugin_Name)){auto t=ValueTree::fromXml(*x);preset=jlimit(0,15,int(t["index"]));lock=bool(t["hold"]);state.replaceState(t);}}
 bool hasEditor()const override{return true;}AudioProcessorEditor*createEditor()override;
 DelayLineData delay[2],tank[8],diff[8];float sr,phase,env,hp[2],lp[2],damp[8],a[N],timing;bool fresh;
 void releaseResources()override{}
 void prepareToPlay(double rate,int)override{sr=rate;for(auto&l:delay)l.init(sr*(VERB?4.2:6.2));for(auto&l:tank)l.init(sr*.21);for(auto&l:diff)l.init(sr*.025);reset();}
 void reset()override{rise=1;phase=env=0;hold=counter=0;pulse=0;for(auto&l:bass)l={};for(auto&l:treble)l={};for(auto&l:band)l={};for(int i=0;i<2;i++)sw[i]=last[i]=sample[i]=0;fresh=true;for(auto&v:hp)v=0;for(auto&v:lp)v=0;for(auto&v:damp)v=0;for(auto group:{delay,tank,diff})for(int i=0;i<(group==delay?2:8);i++)std::fill(group[i].b.begin(),group[i].b.end(),0);}
 struct Pole{
 float z=0;
 float run(float x,float a){float v=(x-z)*a;z+=2*v;return z-v;}
 };
 Pole bass[8],treble[8],band[2];
 float rise=1;float gate=0,pre=0,sw[2]={},last[2]={},sample[2]={};int hold=0,counter=0;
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
 float lo=coef(p[16],sr),hi=coef(p[18],sr),shelf=Decibels::decibelsToGain(p[19]);
 float cut[]={VERB?8200.f:7500.f,VERB?12800.f:3500.f,20000,9300,14300,5100};
 float bw=coef(cut[color],sr),gain[]={1.45f,1.f,0,0,2.45f,1.9f};
 float drive=gain[color]+p[VERB?22:6]*.038f;
 float ca=cosf(p[20]*.007854f),sa=sinf(p[20]*.007854f);
 float swell=p[23]>0?1-expf(-4000/(sr*p[23])):1;
 if(fresh){std::copy(p,p+N,a);timing=time;pre=pred;fresh=false;gate=gm?0:1;}
 int ch=b.getNumChannels();if(!ch)return;
 for(int n=0;n<b.getNumSamples();n++){
 for(int i=0;i<N;i++)a[i]+=s*(p[i]-a[i]);
 timing+=s*(time-timing);pre+=s*(pred-pre);
 float x[]={b.getSample(0,n),b.getSample(ch-1,n)},y[2]={};
 float input=jmax(abs(x[0]),abs(x[1]));if(input>.003f&&input>env*2.5f)rise=0;env=jmax(env*rel,input);rise=jmin(1.f,rise+1000.f/(sr*jmax(1.f,a[23])));
 phase+=6.283185f*a[21]/sr;if(phase>6.283185f)phase-=6.283185f;
 auto filter=[&](float u,int c){hp[c]+=low*(u-hp[c]);lp[c]+=high*(u-hp[c]-lp[c]);return lp[c];};
 auto model=[&](float u,int c){
 if(color!=2)u=band[c].run(u,bw);
 if(color==4){float q=tanhf(u*drive+.24f);u=(q-tanhf(.24f))/drive;}
 else if(drive>.001f)u=tanhf(u*drive)/drive;
 if(color==3){if(counter%2==0)sample[c]=truncf(u*2048)/2048;u=sample[c];}
 if(color==5){float z=u;u=.8f*u+.2f*last[c];last[c]=z;}
 return u;};
 auto soften=[&](float u,int j){float l=treble[j].run(u,hi);return l+(u-l)*shelf;};
 auto spread=[&](float u,int c,int first,int count,float amount){
 for(int j=first;j<first+count;j++){auto&l=diff[4*c+j];float g=.24f+.0052f*amount,z=l.read(sr*.001f*(3.71f+3.32f*j+c*.81f)*(VERB&&mode==2?.56f:1.f));l.put(u+g*z);u=z-g*(u+g*z);}return u;};
#if VERB
 for(int c=0;c<2;c++){
 float u=filter(x[c],c);
 sw[c]+=swell*(abs(u)-sw[c]);
 
 delay[c].put(model(u,c));float offset=1+sr*.001f*pre;
 float early=delay[c].read(offset+sr*(.0081f+c*.0037f))-.64f*delay[c].read(offset+sr*(.0191f+c*.0049f))+.45f*delay[c].read(offset+sr*(.0341f-c*.005f));
 y[c]=early*a[31]*.006f;
 u=delay[c].read(offset);float cloud=spread(u,c,0,4,a[6]);x[c]=u+(cloud-u)*jmin(1.f,a[6]*.022f);}
 float t[8],sum=0;constexpr float lengths[]={29.7,34.9,39.3,43.7,51.1,57.7,63.1,71.9};
 float scale=(.36f+.012f*a[2])*(mode==1?.57f:mode==2?.39f:mode==3?1.64f:1.f);
 for(int j=0;j<8;j++){
 float len=lengths[j]*scale*.001f;
 float z=tank[j].read(sr*(len+.000012f*(a[7]+(color==5?15:0))*sinf(phase+j*2.39f)));
 float u=soften(z,j),l=bass[j].run(u,lo),k=-6.90776f*len/a[1];
 t[j]=l*expf(k/a[17])+(u-l)*expf(k);
 sum+=t[j];y[j%2]+=(j&2?-1:1)*z*.38f;}
 for(int j=0;j<8;j+=2){
 float u=t[j]-.25f*sum,v=t[j+1]-.25f*sum;
 float sign=j&2?-1:1;
 t[j]=ca*u-sa*v*sign;t[j+1]=ca*v+sa*u*sign;}
 for(int j=0;j<8;j++)tank[j].put((j&4?-.55f:.55f)*x[j%2]+t[(j+3)%8]);
#else
 float fb=jmin(.965f,a[2]*.01f);
 for(int c=0;c<2;c++){
 float d=sr*.001f*(timing*(1+a[3]*.01f)*(c?a[31]*.01f:1.f)+.025f*(a[7]+(color==5?18:0))*sinf(phase+c*1.7f)+a[23]*.004f*sinf(phase*11+c));
 float z=delay[c].read(d);if(mode==3)z=.55f*z+.27f*delay[c].read(d*.5f)+.18f*delay[c].read(d*(c?.75f:.3333f));
 z=filter(z,c);
 y[c]=z+(spread(z,c,0,2,a[22])-z)*a[22]*.01f;}
 for(int c=0;c<2;c++){
 float z=soften(y[mode==1?1-c:c],c);z-=bass[c].run(z,lo)*a[17]*.01f;
 z+=(spread(z,c,2,2,a[20])-z)*a[20]*.01f;
 if(mode==2)z=.78f*z+.22f*y[1-c];
 float u=(mode==1?(c?0:.5f*(x[0]+x[1])):x[c])+fb*z;
 delay[c].put(model(u,c));}
#endif
 counter^=1;
 bool open=gm==0;
 if(gm==1||gm==2){
 float detector=gm==1?input:jmax(abs(y[0]),abs(y[1]));
 if(detector>=threshold)hold=holdSamples;
 open=hold>0;if(hold>0)--hold;}
 if(gm==3){double position=pulse-a[29]*.01;position-=floor(position);open=position*period<holdSamples;}
 pulse+=1/period;if(pulse>=1)pulse-=1;
 gate+=(open?attack:release)*((open?1.f:0.f)-gate);
 float mid=.5f*(y[0]+y[1]),mix=a[0]*.01f;
 for(int c=0;c<ch;c++){float wet=mid+(ch==1?0:(y[c]-mid)*a[8]*.01f);float out=(1-mix)*b.getSample(c,n)+mix*wet*(VERB&&a[23]>0?rise:1.f)*(1-(1-gate)*a[28]*.01f)/(1+env*.14f*a[9]);mx[c]=jmax(mx[c],abs(out));b.setSample(c,n,out);}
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
 TextButton tab[3];int page=0;
 int mapped(int i){return i==9?31:i==31?9:i;}
 bool visible(int i){i=mapped(i);return i<2||(page==0?i<10:i>=8+8*page&&i<16+8*page);}
 int slot(int i){i=mapped(i);return i<10?i-2:(i-16)%8;}
 void showPage(int p){page=p;for(int i=0;i<3;i++)tab[i].setToggleState(i==page,dontSendNotification);
 for(int i=0;i<N;i++)knob[i].setVisible(visible(i));for(int i=0;i<6;i++)menu[i].setVisible((i>=3)==(page==2));repaint();}
 Panel(Fx&fx):AudioProcessorEditor(fx),f(fx){
 setLookAndFeel(&skin);setSize(940,474);setResizable(true,true);getConstrainer()->setFixedAspectRatio(940./474);setResizeLimits(705,356,1410,711);
 for(int i=0;i<N;i++){if(i>=10&&i<16)continue;auto&k=knob[i];addAndMakeVisible(k);k.setName(specs[i].name);k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);k.setTextBoxStyle(Slider::TextBoxBelow,false,100,21);
 sa[i]=std::make_unique<State::SliderAttachment>(f.state,specs[i].name,k);
 k.textFromValueFunction=[i](double v){return String(v,(i==1&&VERB)||(i==17&&VERB)||i==21?2:0)+specs[i].unit;};k.updateText();
 int cx=i<2?(i?122:818):293+slot(i)%4*118,cy=i<2?228:159+slot(i)/4*130;
 int r=i<2?86:41;k.setBounds(cx-jmax(54,r),cy-r,2*jmax(54,r),2*r+21);}
 knob[VERB?3:1].onDragStart=[this]{menu[2].setSelectedId(1,sendNotificationSync);};
 for(int i=0;i<6;i++){addAndMakeVisible(menu[i]);menu[i].addItemList(choices[i],1);menu[i].setBounds(28+i%3*163,406,147,32);ca[i]=std::make_unique<State::ComboBoxAttachment>(f.state,specs[i+10].name,menu[i]);}
 for(auto*c:std::initializer_list<Component*>{&prev,&next,&program,&hold})addAndMakeVisible(c);
 program.addItemList(titles,1);program.setBounds(278,30,224,34);prev.setBounds(239,30,34,34);next.setBounds(507,30,34,34);hold.setBounds(754,406,135,32);hold.setClickingTogglesState(true);
 hold.onClick=[this]{f.lock=hold.getToggleState();};program.onChange=[this]{f.recall(program.getSelectedItemIndex());};prev.onClick=[this]{f.recall((f.preset+15)%16);};next.onClick=[this]{f.recall((f.preset+1)%16);};for(int i=0;i<3;i++){auto&t=tab[i];addAndMakeVisible(t);t.setButtonText(i==0?"MAIN":i==1?"TONE":"GATE");t.setBounds(523+72*i,406,68,32);t.onClick=[this,i]{showPage(i);};}
 knob[25].onDragStart=[this]{menu[4].setSelectedId(1,sendNotificationSync);};knob[30].onDragStart=[this]{menu[5].setSelectedId(1,sendNotificationSync);};showPage(0);timerCallback();startTimerHz(25);}
 ~Panel(){setLookAndFeel(nullptr);}
 void timerCallback()override{program.setSelectedId(f.preset+1,dontSendNotification);hold.setToggleState(f.lock,dontSendNotification);repaint(550,14,360,70);repaint(744,375,175,30);
 for(int i:{VERB?3:1,25,30}){int id=i==25?14:i==30?15:12;float alpha=f.param[id]->load()>0?.55f:1.f;if(knob[i].getAlpha()!=alpha){knob[i].setAlpha(alpha);repaint();}}
#if !VERB
 bool free=f.param[12]->load()==0;knob[1].setAlpha(free?1.f:.58f);repaint(0,96,230,48);
#endif
 }
 void resized()override{float scale=getWidth()/940.f;for(auto*c:getChildren())if(!dynamic_cast<ResizableCornerComponent*>(c))c->setTransform(AffineTransform::scale(scale));}
 void paint(Graphics&g)override{
 g.addTransform(AffineTransform::scale(getWidth()/940.f));g.drawImage(metal,0,0,940,474,0,0,metal.getWidth(),metal.getHeight());
 g.setColour(ink);g.fillRoundedRectangle(222,14,690,66,5);
 g.setColour(paper);g.setFont(FontOptions(28,Font::bold));g.drawText(VERB?"MoonHall II":"TideEcho II",28,18,190,34,Justification::left);
 g.setFont(FontOptions(12,Font::bold));g.drawText(VERB?"MH-08    STEREO REVERB":"TE-04    STEREO DELAY",30,51,190,19,Justification::left);
 for(int i=0;i<N;i++){if(!visible(i))continue;int cx=i<2?(i?122:818):293+slot(i)%4*118;
 String label=String(specs[i].name).toUpperCase();
#if !VERB
 if(i==1&&f.param[12]->load()>0)label="SYNC   /   "+choices[2][int(f.param[12]->load())]+"   |   DRAG FOR MS";
#endif
 if((i==25&&f.param[14]->load())||(i==30&&f.param[15]->load())||(VERB&&i==3&&f.param[12]->load()))label+=" (SYNC)";
 g.drawText(label,cx-100,i<2?114:96+slot(i)/4*130,200,20,Justification::centred);}
 g.setColour(Colour(0xff939392));g.drawHorizontalLine(88,28,912);g.drawHorizontalLine(365,28,912);
 g.setColour(glow);g.setFont(FontOptions("Menlo",11,Font::plain));for(int k=0;k<5;k++)g.drawText(String(k*12-48),572+k*71,20,36,16,Justification::centred);
 for(int c=0;c<2;c++){g.drawText(c?"R":"L",563,36+c*15,20,14,Justification::centred);
 float db=Decibels::gainToDecibels(f.peak[c].load());
 for(int i=0;i<48;i++){auto col=i>=44?Colour(0xffff8961):glow;bool on=db>=i-48;g.setColour(col.withAlpha(on?.96f:.1f));g.fillRect(588+i*6,39+c*15,4,9);if(on){g.setColour(col.withAlpha(.13f));g.fillRect(586+i*6,37+c*15,8,13);}}}
 g.setColour(Colour(0xffffae66));
 for(int i=0;i<3;i++)g.drawText(String(specs[10+i+(page==2?3:0)].name).toUpperCase(),28+i*163,381,147,20,Justification::centred);
 g.drawText("S O U N D I N G S     /     E D I T",523,381,212,20,Justification::centred);
 g.drawText(f.param[13]->load()>0?"GATE ACTIVE":"GATE OFF",754,381,135,20,Justification::centred);}
};
AudioProcessorEditor*Fx::createEditor(){return new Panel(*this);}
