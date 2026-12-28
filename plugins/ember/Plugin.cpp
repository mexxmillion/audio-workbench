#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
using namespace ember;
using namespace juce;
using State=AudioProcessorValueTreeState;
static String idFor(int i){return "ember"+String(i);}
static String labelFor(int i){return (i>=KeyMap?String("Key to "):i>=VelocityMap?String("Velocity to "):i>=Direct&&i<OnA?"Bus "+String((i-Direct)/8+1)+" ":i>=Matrix&&i<Fx?"Route "+String((i-Matrix)/3+1)+" ":String())+specs[i].name;}
static String formatted(int i,float v){
 if(i>=A&&i<=FR){
 if(i==S||i==FS)return String(v*100,1)+"%";
 return v<1?String(v*1000,1)+" ms":String(v,1)+" s";
 }
 if(i>=VelocityMap)return (v>=.0005f?String("+"):String())+String(std::abs(v)<.0005f?0.f:v*100,1)+"%";
 if(i==LSteps1||i==LSteps2)return String(v,0);
 if(i==LPhase1||i==LPhase2)return String(v*360,0)+" deg";
 if(i==LSlew1||i==LSlew2)return String(v*1000,0)+" ms";
 if(i>=Direct&&i<OnA){int k=(i-Direct)%8;if(k<3)return String(v,2)+" st";if(k==4)return String(v,2)+" oct";}
 if(i==FineA||i==FineC)return String(v,1)+" ct";
 if(i==Trim)return String(v,1)+" dB";
 if(i==TuneA||i==TuneC)return String(v,0)+" st";
 if(i==Delay1||i==Delay2)return String(v,2)+" s";
 if(i==Cut||i==Center||i==Tone||i==HP||i==LP||i==L1||i==L2||i==Speed||i==Spin)return v>=1000?String(v/1000,2)+" kHz":String(v,v<30?2:0)+" Hz";
 if(i==ember::Time||i==Pre||i==Age||i==Glide)return v<1?String(v*1000,0)+" ms":String(v,2)+" s";
 if(i==Gain||i==Low||i==Mid||i==High||i==Thresh||i==Make)return String(v,1)+" dB";
 if(i==Tune||i==Bend)return String(v,0)+" st";
 if(i==Fine)return String(v,1)+" ct";
 if(i==Env||i==PVel)return String(v,2)+" oct";
 if(i==Comp)return String(v,1)+" : 1";
 if(i==Tempo||i==Oct||i==RatioA||i==RatioB)return String(v,0);
 return String(v*100,0)+"%";
}
static State::ParameterLayout layout(){
 State::ParameterLayout l;
 for(int i=0;i<Count;i++){
 auto s=specs[i];ParameterID id(idFor(i),1);
 if(s.options)l.add(std::make_unique<AudioParameterChoice>(id,labelFor(i),StringArray::fromTokens(s.options,"|",""),int(preset(0)[i])));
 else{
 bool integer=i==LSteps1||i==LSteps2||i==Tune||i==TuneA||i==TuneC||i==RatioA||i==RatioB||i==Tempo||i==Oct||i==Bend;
 NormalisableRange<float> r(s.lo,s.hi,integer?1.f:0.f);
 if(s.log)r=NormalisableRange<float>(s.lo,s.hi,[](float a,float b,float x){return a*std::pow(b/a,x);},[](float a,float b,float x){return std::log(x/a)/std::log(b/a);});
 if(i==Glide||i==Speed||i==Spin)r.skew=.45f;
 if(i>=Direct&&i<OnA&&(i-Direct)%8<3){r.skew=.44f;r.symmetricSkew=true;}
 l.add(std::make_unique<AudioParameterFloat>(id,labelFor(i),r,preset(0)[i],AudioParameterFloatAttributes().withStringFromValueFunction([i](float v,int){return formatted(i,v);})));
 }
 }return l;
}
struct Instrument:AudioProcessor{
 State state{*this,nullptr,"Ember",layout()};
 Engine engine;MidiKeyboardState keys;
 std::atomic<float>* values[Count];std::atomic<int> patch{0};std::atomic<bool> resetNotes{false};
 Instrument():AudioProcessor(BusesProperties().withOutput("Stereo",AudioChannelSet::stereo(),true)){
 for(int i=0;i<Count;i++)values[i]=state.getRawParameterValue(idFor(i));}
 void load(int n){applyPatch(n,preset(n));}
 void applyPatch(int n,const Patch& data){
 for(int i=0;i<Count;i++){auto* param=state.getParameter(idFor(i));param->beginChangeGesture();param->setValueNotifyingHost(param->convertTo0to1(data[i]));param->endChangeGesture();}
 patch=n;resetNotes=true;
 }
 const String getName()const override{return "Ember";}
 bool acceptsMidi()const override{return true;}
 bool producesMidi()const override{return false;}
 double getTailLengthSeconds()const override{return 30;}
 int getNumPrograms()override{return 1;}
 int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}
 const String getProgramName(int)override{return {};}
 void changeProgramName(int,const String&)override{}
 bool isBusesLayoutSupported(const BusesLayout& b)const override{return b.getMainOutputChannelSet()==AudioChannelSet::stereo();}
 void capture(){for(int i=0;i<Count;i++)engine.target[i]=values[i]->load();}
 void prepareToPlay(double sr,int)override{capture();engine.prepare(float(sr));keys.reset();}
 void releaseResources()override{}
 void reset()override{resetNotes=true;}
 void processBlock(AudioBuffer<float>& audio,MidiBuffer& midi) override{
 ScopedNoDenormals guard;int n=audio.getNumSamples();audio.clear();if(!n||audio.getNumChannels()<2)return;
 keys.processNextMidiBuffer(midi,0,n,true);capture();
 if(resetNotes.exchange(false))engine.panic();
 engine.host=0;
 if(auto* play=getPlayHead())if(auto pos=play->getPosition())if(auto bpm=pos->getBpm())engine.host=float(*bpm);
 engine.update();
 auto it=midi.begin();auto* l=audio.getWritePointer(0);auto* r=audio.getWritePointer(1);
 for(int j=0;j<n;j++){
 while(it!=midi.end()&&(*it).samplePosition<=j){
 auto m=(*it).getMessage();++it;
 if(m.isNoteOnOrOff())engine.note(m.getNoteNumber(),m.getFloatVelocity()*(m.isNoteOn()?1:0));
 else if(m.isAllNotesOff()||m.isAllSoundOff())engine.panic();
 else if(m.isPitchWheel())engine.bend=(m.getPitchWheelValue()-8192)/8192.f;
 else if(m.isChannelPressure())engine.pressure=m.getChannelPressureValue()/127.f;
 else if(m.isControllerOfType(1))engine.wheel=m.getControllerValue()/127.f;
 else if(m.isControllerOfType(64))engine.sustain(m.getControllerValue()>=64);
 }
 float pair[2];engine.render(pair);l[j]=pair[0];r[j]=pair[1];
 }midi.clear();
 }
 void getStateInformation(MemoryBlock& b)override{auto tree=state.copyState();tree.setProperty("preset",patch.load(),nullptr);if(auto xml=tree.createXml())copyXmlToBinary(*xml,b);}
 void setStateInformation(const void* d,int n)override{if(auto xml=getXmlFromBinary(d,n))if(xml->hasTagName("Ember")){auto tree=ValueTree::fromXml(*xml);patch=jlimit(0,11,int(tree.getProperty("preset",0)));if(!tree.getChildWithProperty("id",idFor(OnA)).isValid()){
 for(int i=OnA;i<Count;i++){ValueTree node("PARAM");node.setProperty("id",idFor(i),nullptr);node.setProperty("value",specs[i].init,nullptr);tree.addChild(node,-1,nullptr);}
 }
 if(!tree.getChildWithProperty("id",idFor(Bank)).isValid()){
 for(int i=Bank;i<Count;i++){ValueTree node("PARAM");node.setProperty("id",idFor(i),nullptr);node.setProperty("value",specs[i].init,nullptr);tree.addChild(node,-1,nullptr);}
 }
 if(!tree.getChildWithProperty("id",idFor(VelocityMap)).isValid()){
 for(int i=VelocityMap;i<Count;i++){ValueTree node("PARAM");node.setProperty("id",idFor(i),nullptr);node.setProperty("value",0.f,nullptr);tree.addChild(node,-1,nullptr);}
 }
 state.replaceState(tree);resetNotes=true;}}
 bool hasEditor()const override{return true;}
 AudioProcessorEditor* createEditor()override;
};
static const Colour ink(0xff111112),panel(0xff262527),cream(0xfff4e6ce),copper(0xffffb455),sage(0xff85e0c3);
struct Skin:LookAndFeel_V4{
 Skin(){
 setColour(ComboBox::backgroundColourId,ink);setColour(ComboBox::textColourId,cream);
 setColour(ComboBox::outlineColourId,Colour(0xff505254));setColour(ComboBox::arrowColourId,copper);
 setColour(PopupMenu::backgroundColourId,ink);setColour(PopupMenu::textColourId,cream);
 setColour(PopupMenu::highlightedBackgroundColourId,copper);setColour(PopupMenu::highlightedTextColourId,ink);
 setColour(TextButton::buttonColourId,panel);setColour(TextButton::textColourOffId,cream);
 setColour(TextButton::buttonOnColourId,copper);setColour(TextButton::textColourOnId,ink);
 setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);setColour(Slider::textBoxTextColourId,cream);
 }
 Font getComboBoxFont(ComboBox&)override{return Font(FontOptions(14.f,Font::bold));}
 void drawButtonBackground(Graphics& g,Button& b,const Colour&,bool hover,bool down)override{
 auto r=b.getLocalBounds().toFloat().reduced(1);bool on=b.getToggleState();
 g.setColour(Colours::black);g.fillRoundedRectangle(r,5);
 r=r.reduced(1.2f);
 Colour top=on?Colour(0xffffc86e):Colour(0xff424043),base=on?Colour(0xffe58b32):Colour(0xff201f20);
 g.setGradientFill(ColourGradient(down?base:top,0,0,down?top:base,0,r.getHeight(),false));g.fillRoundedRectangle(r,4);
 g.setColour(hover?cream:on?copper:Colour(0xff59575a));g.drawRoundedRectangle(r,4,1);
 }
 Font getTextButtonFont(TextButton&,int h)override{return Font(FontOptions(h<29?13.f:14.5f,Font::bold));}
 void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float start,float end,Slider& s)override{
 float cx=x+w*.5f,cy=y+h*.5f,r=std::min(w,h)*.48f,angle=start+(end-start)*pos;
 bool large=r>47;Colour col=s.findColour(Slider::rotarySliderFillColourId);
 auto mark=[&](float theta,float from,float to,float width){
 g.drawLine(cx+sin(theta)*from,cy-cos(theta)*from,cx+sin(theta)*to,cy-cos(theta)*to,width);};
 int n=large?40:16;
 for(int k=0;k<=n;k++){
 float t=float(k)/n;g.setColour(k%4==0?cream:cream.withAlpha(.53f));
 mark(start+(end-start)*t,r*(k%4==0?.81f:.88f),r,k%4==0?1.7f:1.f);}
 float origin=s.getMinimum()<0?(start+end)*.5f:start;
 Path arc;arc.addCentredArc(cx,cy,.79f*r,.79f*r,0,std::min(angle,origin),std::max(angle,origin),true);
 g.setColour(col);g.strokePath(arc,PathStrokeType(large?3.f:1.8f));
 r*=.73f;
 auto circle=[&](float rad,float dy,Colour top,Colour bottom){
 g.setGradientFill(ColourGradient(top,cx-r*.4f,cy-r+dy,bottom,cx+r*.28f,cy+r+dy,false));g.fillEllipse(cx-rad,cy-rad+dy,2*rad,2*rad);};
 circle(r+1,3,Colours::black,Colour(0xff090809));
 circle(r,0,Colour(0xff757171),Colour(0xff161519));
 for(int i=0;i<72;i++){g.setColour(Colours::black.withAlpha(.44f));mark(float(i*tau/72),r*.84f,r,1);}
 circle(.86f*r,0,Colour(0xff504d4c),Colour(0xff111112));
 g.setColour(s.isMouseOverOrDragging()?col:cream);mark(angle,.2f*r,.89f*r,large?5:2.8f);
 }
 void drawLinearSlider(Graphics& g,int x,int y,int w,int h,float pos,float,float,Slider::SliderStyle,Slider&)override{
 float cx=x+w*.5f;g.setColour(Colour(0xff090909));g.fillRoundedRectangle(cx-4,y-4,8,h+8,3);
 for(int i=0;i<=8;i++){g.setColour(cream.withAlpha(.58f));g.drawHorizontalLine(y+h*i/8,cx-17,cx-9);}
 g.setColour(sage);g.fillRect(cx-1.5f,pos,3.f,float(y+h)-pos+2);
 g.setColour(Colours::black);g.fillRoundedRectangle(cx-14,pos-7,28,17,2);
 g.setGradientFill(ColourGradient(Colour(0xff91877c),cx,pos-7,Colour(0xff252225),cx,pos+5,false));g.fillRoundedRectangle(cx-13,pos-7,26,14,2);
 g.setColour(cream);g.fillRect(cx-13,pos-1,26.f,2.f);
 }
};
struct Editor:AudioProcessorEditor,private Timer{
 Instrument& synth;Skin skin;MidiKeyboardComponent keyboard;
 ComboBox menu;TextButton tabs[7],stop{"Panic"},prev{"<"},next{">"},init{"INIT"},undo{"Undo Init"};
 struct Control{
 Label label;Slider knob;ComboBox choice;TextButton button;
 std::unique_ptr<State::SliderAttachment> sa;std::unique_ptr<State::ComboBoxAttachment> ca;
 int gate=-1;
 };
 Control controls[Count];int page=0,shownBank=-1,shownMix=-1,shownFilter=-1,styles[2]{-1,-1},ltype[2]{-1,-1};Patch backup{};int oldIndex=0;
 struct Readout:Component{
 String name,amount;
 void paint(Graphics& g)override{
 auto r=getLocalBounds().toFloat().reduced(2);
 g.setColour(Colour(0xff0e0d0d));g.fillRoundedRectangle(r,7);
 g.setColour(copper);g.drawRoundedRectangle(r,7,1.5f);
 g.setColour(cream);g.setFont(Font(FontOptions(14.f,Font::bold)));
 g.drawFittedText(name,7,5,getWidth()-14,19,Justification::centred,1);
 g.setColour(copper);g.setFont(Font(FontOptions(24.f,Font::bold)));
 g.drawText(amount,5,23,getWidth()-10,31,Justification::centred);
 }
 } bubble;
 int moving=-1;double hideAt=0;
 void readout(int i){
 auto& k=controls[i].knob;auto r=k.getBounds();
 bubble.name=labelFor(i);
 if(i>=A&&i<=FR)bubble.name=String(i>=FA?"Filter":"Amp")+" "+StringArray{"Attack","Decay","Sustain","Release"}[(i-A)%4];
 if(i>=Direct&&i<OnA)bubble.name=StringArray{"Amp env","Filter env","LFO 1","LFO 2"}[(i-Direct)/8]+" to "+specs[i].name;
 bubble.amount=formatted(i,float(k.getValue()));
 bubble.setBounds(jlimit(15,getWidth()-211,r.getCentreX()-98),r.getY()>86?r.getY()-82:r.getBottom()+3,196,59);
 bubble.setVisible(true);bubble.toFront(false);bubble.repaint();
 }
 struct Plate{int x,y,w,h;String text;Colour color;};
 std::vector<Plate> plates;
 float value(int i)const{return synth.values[i]->load();}
 void change(int i,float val){
 auto* par=synth.state.getParameter(idFor(i));par->beginChangeGesture();par->setValueNotifyingHost(par->convertTo0to1(val));par->endChangeGesture();
 }
 bool enabled(int i)const{return i==Bypass?!value(i):i==OnArp?value(i)&&value(Arp):value(i)>0;}
 void flip(int i){
 bool on=!enabled(i);
 if(i==OnArp&&on&&!value(Arp))change(Arp,1);
 if(i>=OnDirt&&i<=OnMaster&&on)change(Bypass,0);
 change(i,i==Bypass?!on:on);timerCallback();
 }
 void use(int n){
 if(n==9){if(!undo.isEnabled()){for(int i=0;i<Count;i++)backup[i]=value(i);oldIndex=synth.patch;undo.setEnabled(true);}page=0;}
 else undo.setEnabled(false);
 synth.load(n);resized();timerCallback();repaint();
 }
 Editor(Instrument& s):AudioProcessorEditor(s),synth(s),keyboard(s.keys,MidiKeyboardComponent::horizontalKeyboard){
 setLookAndFeel(&skin);
 addAndMakeVisible(menu);for(int i=0;i<12;i++)menu.addItem(names[i],i+1);
 menu.setColour(ComboBox::textColourId,copper);menu.setJustificationType(Justification::centred);
 menu.setSelectedId(s.patch+1,dontSendNotification);
 menu.onChange=[this]{if(menu.getSelectedId()>0)use(menu.getSelectedId()-1);};
 const char* titles[]={"SOUND","VOICE","ARP & LFO","MODULATION","MATRIX","EFFECTS","MIDI"};
 for(int j=0;j<7;j++){auto& t=tabs[j];addAndMakeVisible(t);t.setButtonText(titles[j]);t.onClick=[this,j]{page=j;resized();timerCallback();repaint();};}
 for(auto* b:{&stop,&prev,&next,&init,&undo})addAndMakeVisible(b);
 stop.onClick=[this]{synth.resetNotes=true;};prev.onClick=[this]{use((synth.patch+11)%12);};next.onClick=[this]{use((synth.patch+1)%12);};
 init.onClick=[this]{use(9);};undo.setEnabled(false);undo.onClick=[this]{synth.applyPatch(oldIndex,backup);undo.setEnabled(false);timerCallback();repaint();};
 for(int i=0;i<Count;i++){
 auto& c=controls[i];auto spec=specs[i];addChildComponent(c.label);
 c.label.setJustificationType(Justification::centred);c.label.setColour(Label::textColourId,cream);c.label.setFont(Font(FontOptions(14.f,Font::bold)));
 if((i>=OnA&&i<=OnMaster)||i==Bypass){addChildComponent(c.button);c.button.onClick=[this,i]{flip(i);};c.button.setTitle(labelFor(i));}
 else if(spec.options){addChildComponent(c.choice);c.choice.addItemList(StringArray::fromTokens(spec.options,"|",""),1);
 c.ca=std::make_unique<State::ComboBoxAttachment>(s.state,idFor(i),c.choice);}
 else{addChildComponent(c.knob);bool fader=i>=A&&i<=FR;
 c.knob.setSliderStyle(fader?Slider::LinearVertical:Slider::RotaryHorizontalVerticalDrag);
 c.knob.setTextBoxStyle(Slider::TextBoxBelow,true,80,17);
 c.knob.setColour(Slider::rotarySliderFillColourId,(i>=Direct&&i<OnA)||i>=KeyMap?sage:copper);
 c.sa=std::make_unique<State::SliderAttachment>(s.state,idFor(i),c.knob);c.knob.setMouseDragSensitivity(175);
 c.knob.setDoubleClickReturnValue(true,preset(9)[i]);}
 if(c.ca||c.sa){
 if(c.sa)c.knob.onDragEnd=[this,i]{if(moving==i){readout(i);moving=-1;hideAt=juce::Time::getMillisecondCounterHiRes()+650;}};
 if(c.sa)c.knob.onDragStart=[this,i]{
 moving=i;readout(i);
 if(i>=Direct&&i<OnA){if(!enabled(OnDirect))change(OnDirect,1);
 if(i>=Direct+16&&!enabled(OnL1+(i-Direct-16)/8))change(OnL1+(i-Direct-16)/8,1);}
 if(i>=Matrix&&i<Fx&&!enabled(OnMatrix))change(OnMatrix,1);
 };
 auto reset=[this,i]{if(moving==i)readout(i);if(!page||page==1)repaint();};
 if(c.ca)c.choice.onChange=reset;else c.knob.onValueChange=reset;}
 }
 addAndMakeVisible(keyboard);keyboard.setLowestVisibleKey(36);keyboard.setKeyWidth(24);
 keyboard.setColour(MidiKeyboardComponent::whiteNoteColourId,cream);keyboard.setColour(MidiKeyboardComponent::keyDownOverlayColourId,copper);
 bubble.setInterceptsMouseClicks(false,false);bubble.setAlwaysOnTop(true);addChildComponent(bubble);
 setSize(1100,714);timerCallback();startTimerHz(12);
 }
 ~Editor()override{stopTimer();setLookAndFeel(nullptr);}
 void timerCallback()override{
 if(moving<0&&bubble.isVisible()&&juce::Time::getMillisecondCounterHiRes()>=hideAt)bubble.setVisible(false);
 if(shownBank!=value(Bank)||shownMix!=value(Mixer)||shownFilter!=value(Model)||styles[0]!=value(StyleA)||styles[1]!=value(StyleF)||ltype[0]!=value(Type1)||ltype[1]!=value(Type2)){resized();repaint();}
 if(menu.getSelectedId()!=synth.patch+1)menu.setSelectedId(synth.patch+1,dontSendNotification);
 for(int i=0;i<Count;i++){
 auto& c=controls[i];
 if(c.button.isVisible()){
 bool on=enabled(i);String prefix=i==OnArp?"ARP  ":i==Bypass?"FX  ":"";
 c.button.setButtonText(prefix+(on?"ON":"OFF"));c.button.setToggleState(on,dontSendNotification);}
 if(!c.knob.isVisible()&&!c.choice.isVisible())continue;
 bool active=c.gate<0||enabled(c.gate);
 if(page==5&&i!=Gain&&value(Bypass))active=false;
 if((i==Tune||i==Fine||i==RatioB||i==Hard)&&value(Bank)==0&&value(CoreB)==3)active=false;
 if(i>=Direct+16&&i<OnA&&!enabled(OnL1+(i-Direct-16)/8))active=false;
 if(i==ember::Time&&value(DSync))active=false;
 if(i>=Direct&&i<OnA&&((shownBank==2&&(i-Direct)%8==1)||(shownBank>=2&&(i-Direct)%8==2)))active=false;
 if((i==R||i==FR)&&!value(i==R?StyleA:StyleF)&&value(i==R?DReleaseA:DReleaseF))active=false;
 if(i==JDepth&&!value(JPwm))active=false;
 if(i==Track&&value(Follow))active=false;
 if((i==L1&&value(Clock1))||(i==L2&&value(Clock2)))active=false;
 float alpha=active?1.f:.55f;c.knob.setAlpha(alpha);c.choice.setAlpha(alpha);c.label.setAlpha(alpha);
 }
 }
 void box(int x,int y,int w,int h,String title="",Colour col=copper){plates.push_back({x,y,w,h,title,col});}
 void power(int i,int x,int y,int w=58,int h=29){auto& b=controls[i].button;b.setBounds(x,y,w,h);b.setVisible(true);}
 void put(int i,int x,int y,int w,int h,String name="",int gate=-1){
 auto& c=controls[i];c.gate=gate;int title=name=="-"?0:19;
 if(title){c.label.setText(name.isEmpty()?specs[i].name:name,dontSendNotification);c.label.setBounds(x,y,w,title);c.label.setVisible(true);}
 if(c.ca){c.choice.setBounds(x+3,y+title+(h-title-30)/2,w-6,30);c.choice.setVisible(true);}
 else{c.knob.setBounds(x,y+title,w,h-title);c.knob.setVisible(true);}
 }
 void row(int x,int y,int w,int h,std::initializer_list<int> list,int gate=-1){
 int dx=w/int(list.size());for(int i:list){put(i,x,y,dx,h,"",gate);x+=dx;}}
 void resized()override{
 moving=-1;bubble.setVisible(false);plates.clear();for(auto& c:controls){c.knob.setVisible(false);c.choice.setVisible(false);c.label.setVisible(false);c.button.setVisible(false);}
 prev.setBounds(204,15,34,35);menu.setBounds(240,15,189,35);next.setBounds(431,15,34,35);
 init.setBounds(481,15,63,35);undo.setBounds(549,15,88,35);power(OnArp,657,15,92,35);power(Bypass,754,15,84,35);stop.setBounds(850,15,62,35);
 put(Gain,998,1,76,64,"-");
 for(int j=0;j<7;j++){tabs[j].setBounds(23+j*151,69,147,34);tabs[j].setToggleState(page==j,dontSendNotification);}
 keyboard.setBounds(21,627,1058,76);
 shownBank=int(value(Bank));shownMix=int(value(Mixer));shownFilter=int(value(Model));
 int b=shownBank,m=shownMix,f=shownFilter;
 for(int i:{LevelA,LevelB,Width,JDepth,Sub,Noise,Cut,Res,Drive,Track}){
 bool fader=!page&&((b==2&&(i==LevelA||i==LevelB||i==Width||i==JDepth))||(m==1&&(i==Sub||i==Noise))||(f==1&&(i==Cut||i==Res||i==Drive||i==Track)));
 controls[i].knob.setSliderStyle(fader?Slider::LinearVertical:Slider::RotaryHorizontalVerticalDrag);
 }
 for(int j=0;j<2;j++){
 styles[j]=int(value(StyleA+j));ltype[j]=int(value(Type1+j));
 for(int i:{L1+j*2,Delay1+j,LPhase1+j,LSteps1+j})
 controls[i].knob.setSliderStyle(ltype[j]==1?Slider::LinearVertical:Slider::RotaryHorizontalVerticalDrag);
 for(int k=0;k<4;k++)controls[A+j*4+k].knob.setSliderStyle(styles[j]==1?Slider::LinearVertical:Slider::RotaryHorizontalVerticalDrag);
 }
 if(page==0){
 box(21,113,486,340,"OSCILLATORS");
 box(514,113,232,340,"MIXER");
 box(753,113,326,340,"FILTER");power(OnFilter,836,118,55,30);
 put(Bank,292,118,205,31,"-");put(Mixer,591,118,150,31,"-");put(Model,905,118,164,31,"-");
 if(b!=2){
 for(int i=0;i<(b==3?2:3);i++){
 int y=155+i*98;
 power(OnA+i,30,y+46,54,29);
 put(i==0?WaveA:i==1?WaveB:WaveC,88,y+47,137,33,"-",OnA+i);
 put(i==0?TuneA:i==1?Tune:TuneC,228,y+1,90,91,"Tune",OnA+i);
 put(i==0?FineA:i==1?Fine:FineC,318,y+1,90,91,"Fine",OnA+i);
 put(i==0?LevelA:i==1?LevelB:LevelC,408,y+1,90,91,"Level",OnA+i);
 }
 if(b==3){put(Hard,29,366,128,63,"Sync");put(FM,161,351,110,92,"B to pitch");put(PWM,271,351,110,92,"B to width");put(FilterFM,381,351,116,92,"B to filter");}
 }else{
 for(int i=0;i<2;i++){
 int x=35+237*i;power(OnA+i,x+153,157,63,29);
 put(i?LevelB:LevelA,x+136,195,87,94,"Level",OnA+i);
 }
 put(JRange,29,306,105,60,"Range");put(Width,140,295,102,99,"Width",OnB);
 put(JPwm,245,309,139,60,"PWM source",OnB);put(JDepth,388,295,111,99,"PWM depth",OnB);
 put(JSub,135,404,145,37,"-",OnSub);
 }
 put(Trim,524,158,101,92,"Input");
 if(m==1)put(JHP,622,168,116,63,"High-pass");
 else put(m==0?Loop:m==2?PSat:Blend,622,158,116,92,m==0?"Feedback":m==2?"VCA color":"A / B");
 power(OnSub,527,302,55,28);power(OnNoise,637,302,55,28);
 put(Sub,521,338,106,102,"Sub level",OnSub);put(Noise,631,338,106,102,"Noise level",OnNoise);
 if(f==1){
 put(Cut,763,158,96,176,"Cutoff",OnFilter);put(Res,859,158,116,176,"Resonance",OnFilter);put(Drive,975,158,96,176,"Drive",OnFilter);
 }else{
 put(Cut,763,155,175,178,"CUTOFF",OnFilter);put(Res,938,155,131,92,f==0?"Emphasis":"Resonance",OnFilter);
 put(Drive,938,249,131,92,f==1?"OTA drive":f==2?"Cell drive":"Drive",OnFilter);}
 put(Env,761,346,103,97,"Env amount",OnFilter);
 put(Track,864,346,94,97,"Key track",OnFilter);
 if(f==0)put(DSlope,959,357,114,66,"Slope",OnFilter);
 else if(f==1){put(JMode,959,341,114,50,"Mode",OnFilter);put(JPol,959,395,114,50,"Polarity",OnFilter);}
 else if(f==2)put(PVel,959,346,114,97,"Velocity CV",OnFilter);
 else put(Variation,959,346,114,97,"Tolerance",OnFilter);
 for(int j=0;j<2;j++){
 int x=21+j*533;box(x,460,525,133,j?"F ENV":"AMP",sage);put(StyleA+j,x+74,465,125,31,"-");
 for(int k=0;k<4;k++)put(A+j*4+k,x+196+61*k,467,61,119,StringArray{"Attack","Decay","Sustain","Release"}[k]);
 if(!styles[j])put(DReleaseA+j,x+439,483,83,77,"Tail");
 else if(styles[j]==1)put(JKeyA+j,x+439,467,83,119,"Key rate");
 else put(PVelA+j,x+439,467,83,119,"Velocity");
 }
 }
 if(page==1){
 box(21,113,1058,114,"OSCILLATOR BANK");
 put(Bank,38,148,193,67,"Model");
 if(!b)row(242,141,815,81,{CoreA,CoreB,CoreC,RatioA,RatioB,Width,PwC});
 if(b==1)row(242,141,815,81,{RatioA,RatioB,Width,PwC,DFm});
 if(b==2)row(242,141,815,81,{JRange,Width,JPwm,JDepth,JSub});
 if(b==3)row(242,141,815,81,{RatioA,RatioB,Width,PTwo,Hard});
 box(21,234,1058,114,"MIXER & MODULATION");
 if(!b)row(28,264,1042,79,{SubForm,Color,SubSrc,Blend,Hard,FM,PWM,FilterFM});
 if(b==1)row(28,264,1042,79,{SubForm,Color,SubSrc,Blend});
 if(b==2)row(28,264,1042,79,{SubForm,Color,Blend});
 if(b==3)row(28,264,1042,79,{SubForm,Color,SubSrc,Blend,FM,PWM,FilterFM});
 box(21,355,1058,114,"VOICE CHARACTER");row(28,385,1042,79,{StyleA,StyleF,Follow,Drift,Variation,Spread,Pan});
 box(21,476,1058,117,"PERFORMANCE");row(28,506,1042,81,{Mode,Glide,Vel,Vib,Bend,Retrig});
 }
 if(page==2){
 box(21,113,1058,156,"ARPEGGIATOR");row(31,151,1038,109,{Arp,Rate,Oct,Gate,Swing,Latch,Tempo,Sync},OnArp);
 for(int j=0;j<2;j++){int y=276+j*162;box(21,y,1058,155,"LFO "+String(j+1),sage);power(OnL1+j,95,y+7);
 put(Type1+j,173,y+6,151,31,"-",OnL1+j);
 int kind=ltype[j];int extra=kind==1?LSteps1:kind==2?LSlew1:LWander1;
 row(27,y+40,890,106,{Shape1+2*j,Clock1+j,L1+2*j,Delay1+j,LReset1+j,LPhase1+j},OnL1+j);
 put(extra+j,924,y+40,138,106,kind==1?"Steps":kind==2?"Lag time":"Wander",OnL1+j);}
 }
 if(page==3){
 const char* from[]={"AMP ENV","FILTER ENV","LFO 1","LFO 2"};
 for(int j=0;j<4;j++){int y=148+j*112;box(21,y,1058,107,from[j],sage);
 if(j>1)power(OnL1+j-2,37,y+53);else if(!j)power(OnDirect,131,113);
 for(int k=0;k<8;k++)put(Direct+j*8+k,150+k*115,y+8,112,98,"",OnDirect);}
 }
 if(page==4){
 for(int j=0;j<6;j++){
 int x=21+(j%2)*533,y=113+(j/2)*127;box(x,y,525,120,"ROUTE "+String(j+1),sage);
 row(x+9,y+29,506,87,{Matrix+j*3,Matrix+j*3+1,Matrix+j*3+2},OnMatrix);}
 box(21,494,1058,99,"MATRIX");power(OnMatrix,36,539);
 put(CrossE,350,500,140,88);put(CrossL,585,500,140,88);
 }
 if(page==6){
 for(int j=0;j<2;j++){
 int first=j?KeyMap:VelocityMap;int y=113+j*243;Colour col=j?sage:copper;
 box(21,y,1058,111,j?"KEY POSITION":"NOTE VELOCITY",col);
 box(21,y+117,525,114,j?"KEY / AMP ENV":"VEL / AMP ENV",col);
 box(553,y+117,526,114,j?"KEY / FILTER ENV":"VEL / FILTER ENV",col);
 for(int k=0;k<6;k++)put(first+k,213+143*k,y+6,135,98);
 for(int k=0;k<8;k++)put(first+6+k,176+532*(k/4)+90*(k%4),y+124,89,100,StringArray{"Attack","Decay","Sustain","Release"}[k%4]);
 }}
 if(page==5){
 const char* section[]={"DISTORTION","EQUALIZER","COMPRESSOR","CHORUS","PHASER","DELAY","TAPE ECHO","REVERB","MASTER"};
 int start[]={Dirt,Low,Thresh,Chorus,Phase,Delay,Echo,Verb,HP,Bypass};
 for(int j=0;j<9;j++){int x=21+(j%3)*355,y=113+(j/3)*162;
 box(x,y,348,155,section[j]);power(OnDirt+j,x+274,y+7);
 int n=start[j+1]-start[j],w=336/n;
 for(int i=0;i<n;i++){int idx=start[j]+i;put(idx,x+6+i*w,y+40,w,106,idx==DSync?"Sync":idx==Dirt?"Drive":idx==Phase||idx==Chorus||idx==Verb||idx==Delay||idx==Echo?"Mix":"",OnDirt+j);}}
 }
 }
 void paint(Graphics& g)override{
 g.fillAll(Colour(0xff131214));
 auto text=[&](String str,int x,int y,int w,int h,float size,Colour color,bool center=true){
 g.setColour(color);g.setFont(Font(FontOptions(size,Font::bold)));g.drawText(str,x,y,w,h,center?Justification::centred:Justification::centredLeft);};
 for(int x:{0,1087}){
 g.setGradientFill(ColourGradient(Colour(0xff512c1c),x,0,Colour(0xffab6235),x+9,0,false));g.fillRect(x,0,13,714);
 for(int j=0;j<13;j++){g.setColour(Colours::black.withAlpha(.18f+.11f*std::sin(j*7.f)));g.drawVerticalLine(x+j,0,714);}}
 g.setColour(copper);for(int i=0;i<3;i++){Path p;float x=34+i*14;p.startNewSubPath(x,47);p.lineTo(x+6,29);p.lineTo(x+20,16);p.lineTo(x+14,34);p.closeSubPath();g.fillPath(p);}
 text("EMBER",91,11,107,42,30,cream);text("OUTPUT",920,14,75,35,14,cream);
 for(auto& card:plates){
 Rectangle<float> r(card.x,card.y,card.w,card.h);
 g.setColour(Colours::black);g.fillRoundedRectangle(r.expanded(1.5f),7);
 g.setGradientFill(ColourGradient(Colour(0xff302f31),0,r.getY(),Colour(0xff212022),0,r.getBottom(),false));g.fillRoundedRectangle(r,6);
 g.setColour(Colour(0xff575354));g.drawRoundedRectangle(r.reduced(.6f),6,1);
 text(card.text,card.x+15,card.y+7,card.w-30,26,16,card.color,false);
 }
 auto display=[&](Path& path,int x,int y,int w,int h,Colour col){
 g.setColour(Colour(0xff0c0e0f));g.fillRoundedRectangle(x,y,w,h,4);
 for(int i=1;i<8;i++){g.setColour(col.withAlpha(.055f));g.drawVerticalLine(x+i*w/8,y,y+h);}
 for(float width:{9.f,5.f,2.f}){g.setColour(col.withAlpha(width==2?1.f:.09f));g.strokePath(path,PathStrokeType(width,PathStrokeType::curved,PathStrokeType::rounded));}
 };
 if(!page){
 int b=shownBank;
 auto line=[&](int x,int y,int w,int h){g.setColour(Colour(0xff514e50));g.fillRect(x,y,w,h);};
 auto style=[](int i){return i==0?copper:i==1?sage:i==2?Colour(0xffb8b4ff):cream;};
 for(int n=0;n<3;n++){int x=n==0?32:n==1?525:764;int len=n==0?464:n==1?210:304;
 g.setColour(style(n==0?b-1:n==1?shownMix:shownFilter));g.fillRect(x,151,len,2);}
 auto scope=[&](int j,int core,int wave,int x,int y,int width,int height){
 float pw=value(j==2?PwC:Width);
 Path curve;for(int t=0;t<=width-12;t++){
 float ph=wrap(.005f+t*1.99f/(width-12));float a=source(core,wave,ph,.00001f,pw,0);
 float cy=y+height*.5f-height*.35f*clamp(a,-1.25f,1.25f);
 if(!t)curve.startNewSubPath(x+6,cy);else curve.lineTo(x+6+t,cy);}
 display(curve,x,y,width,height,enabled(OnA+j)?style(b-1):Colours::grey);
 };
 if(b!=2){
 for(int j=0;j<(b==3?2:3);j++){
 int y=155+98*j;
 text(String::charToString('A'+j),30,y+6,54,37,28,enabled(OnA+j)?cream:Colours::grey);
 int core=b==3?2:b==1?0:int(value(CoreA+j));if(core==3)core=value(CoreA);
 scope(j,core,int(value(j==0?WaveA:j==1?WaveB:WaveC)),91,y+8,131,38);
 if(j<2)line(34,y+95,458,1);
 }
 }else{
 for(int j=0;j<2;j++){int x=35+237*j;text(j?"PULSE":"SAW",x,157,134,30,16,sage,false);scope(j,1,j,x,199,131,75);}
 line(34,288,458,1);line(34,399,458,1);
 text("Sub range",39,404,91,37,14,cream,false);text("Single clock",316,404,158,37,14,sage);
 }
 line(525,257,210,1);line(630,270,1,168);
 text("SUB",527,269,92,24,14,cream,false);text("NOISE",637,269,92,24,14,cream,false);
 for(int j=0;j<2;j++){
 int x=35+533*j;auto norm=[&](int k){return synth.state.getParameter(idFor(A+4*j+k))->getValue();};
 float tail=styles[j]||!value(DReleaseA+j)?norm(3):value(DReleaseA+j)==1?norm(1):.05f;
 float peak=x+11+41*norm(0),knee=peak+9+37*norm(1),rest=x+165-46*tail,level=575-68*norm(2);
 Path env;env.startNewSubPath(x+6,575);env.lineTo(peak,507);env.quadraticTo(peak+4,level,knee,level);env.lineTo(rest,level);env.quadraticTo(rest+4,575,x+171,575);
 display(env,x,499,177,84,sage);
 }
 }
 if(page==6){
 text("Soft  /  Hard",36,151,150,24,15,cream,false);text("Center at 64",36,175,150,21,14,cream,false);
 text("Low  /  High",36,394,150,24,15,cream,false);text("Center at MIDI 60",36,418,156,21,14,cream,false);
 }
 if(page==3)text("ALL ROUTES",32,115,98,24,14,cream,false);
 if(page==2)text(enabled(OnArp)?"ARP ON":"Use ARP above to start",196,121,220,23,14,cream,false);
 const char* hints[]={"Swap oscillators, mixer and filter independently above. Double-click a dial to reset it. Voice opens more controls.",
 "Balance blends A and B. Choose Custom to assign each oscillator its own model.",
 "Swap each LFO above. Global uses the Voice reset setting. Assign destinations on Modulation or Matrix.",
 "Each row sends one source to eight destinations. Center a dial to remove that connection.",
 "Choose a source and target, then turn Amount. Select Env mix or LFO mix to use the blend controls.",
 "FX at the top bypasses the whole rack. Choose Seconds in Delay Sync to set time manually.",
 "Turn right for more on harder or higher notes. Turn left to reverse. Double-click to clear a mapping."};
 text(page==5&&!enabled(Bypass)?"FX rack is off. Click FX OFF above or turn on an effect to hear the rack.":String(hints[page]),22,596,1056,27,14,cream);
 }
};
AudioProcessorEditor* Instrument::createEditor(){return new Editor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Instrument();}
