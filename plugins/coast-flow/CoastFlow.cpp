#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
using namespace juce;
namespace F=flow;
namespace {
using Tree=AudioProcessorValueTreeState;
StringArray opts(int i){return StringArray::fromTokens(F::spec[i].options,"|","");}
Tree::ParameterLayout layout(){
 Tree::ParameterLayout l;
 for(int i=0;i<F::N;++i){
  auto s=F::spec[i];ParameterID id{s.id,1};
  if(*s.options)l.add(std::make_unique<AudioParameterChoice>(id,s.name,opts(i),int(s.def)));
  else l.add(std::make_unique<AudioParameterFloat>(id,s.name,NormalisableRange<float>(s.lo,s.hi,i==F::hz||i==F::smooth||i==F::decay?.1f:1.f),s.def,AudioParameterFloatAttributes().withLabel(s.unit)));
 }
 return l;
}
class Flow:public AudioProcessor{
public:
 Tree state{*this,nullptr,"CoastFlow",layout()};
 F::Engine e;
 std::atomic<float>* param[F::N];
 std::atomic<float> value{1},bpm{120},bar{4},progress{1};
 std::atomic<int> note{-1};
 std::atomic<bool> pending{false};
 Flow():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withInput("Sidechain",AudioChannelSet::stereo(),false).withOutput("Output",AudioChannelSet::stereo(),true)){
  for(int i=0;i<F::N;i++)param[i]=state.getRawParameterValue(F::spec[i].id);
 }
 F::Params settings()const{F::Params p;for(int i=0;i<F::N;i++)p[i]=param[i]->load();return p;}
 void prepareToPlay(double sr,int)override{e.prepare(sr);}
 void releaseResources()override{}
 bool isBusesLayoutSupported(const BusesLayout& b)const override{
  auto c=b.getMainInputChannelSet();return c==b.getMainOutputChannelSet()&&(c.size()==1||c.size()==2)&&b.getChannelSet(true,1).size()<=2;
 }
 void processBlock(AudioBuffer<float>& b,MidiBuffer& m)override{
  ScopedNoDenormals guard;double pos=NAN;bool play=false;
  if(auto* h=getPlayHead())if(auto t=h->getPosition()){
   play=t->getIsPlaying();if(auto x=t->getPpqPosition())pos=*x;
   if(auto x=t->getBpm())bpm=float(*x);
   if(auto x=t->getTimeSignature();x&&x->denominator)bar=4.f*x->numerator/x->denominator;
  }
  e.p=settings();e.begin(bpm,bar,play,pos);if(pending.exchange(false))e.trigger();
  auto it=m.begin();auto d=b.getArrayOfWritePointers();int nc=getMainBusNumOutputChannels();
  for(int i=0;i<b.getNumSamples();i++){
    while(it!=m.end()&&(*it).samplePosition<=i){
      auto a=*it;if(a.numBytes==3&&(a.data[0]&240)==144&&a.data[2]){note=a.data[1];e.midi(a.data[1],a.data[2]/127.);}
      ++it;
    }
    double l=d[0][i],r=d[nc-1][i],sc=0;
    for(int c=nc;c<b.getNumChannels();c++)sc=std::max(sc,std::abs(double(d[c][i])));
    e.tick(l,r,sc);d[0][i]=nc==2?l:(l+r)*.5;if(nc==2)d[1][i]=r;
  }
  m.clear();value=e.env;progress=e.age>=1e5?1:F::fract(e.age/e.p.length(e.bar));
 }
    AudioProcessorEditor* createEditor()override;
    bool hasEditor()const override{return true;}
    const String getName()const override{return "Coast Flow";}
    bool acceptsMidi()const override{return true;}
    bool producesMidi()const override{return false;}
    double getTailLengthSeconds()const override{return 12;}
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const String getProgramName(int)override{return {};}
    void changeProgramName(int,const String&)override{}
    void getStateInformation(MemoryBlock& b)override{copyXmlToBinary(*state.copyState().createXml(),b);}
    void setStateInformation(const void* data,int size)override{
        if(auto x=getXmlFromBinary(data,size);x && x->hasTagName("CoastFlow"))state.replaceState(ValueTree::fromXml(*x));
    }
};
class View:public AudioProcessorEditor,private Timer{
 Flow& f;
 Colour bg{0xff25272d},panel{0xff363940},dark{0xff2b2e35},text{0xfff4f5fa},muted{0xffbdc3d1},mint{0xff54eddb},violet{0xffc09aff},gold{0xffffcb56},sky{0xff62caff},coral{0xffff936e};
 Rectangle<int> rect[F::N],pad{376,174,524,114};
 int moving=-1;float start=0;
 F::Params p;
 RangedAudioParameter* param(int i){return f.state.getParameter(F::spec[i].id);}
 void change(int i,float v){auto* a=param(i);a->setValueNotifyingHost(a->convertTo0to1(v));}
 void set(int i,float v){param(i)->beginChangeGesture();change(i,v);param(i)->endChangeGesture();}
 void timerCallback()override{repaint();}
public:
 View(Flow& x):AudioProcessorEditor(x),f(x){setSize(932,590);startTimerHz(30);}
 ~View()override{end();}
 void paint(Graphics& g)override{
  p=f.settings();for(auto& a:rect)a={};
  auto box=[&](Rectangle<int> r,Colour c){g.setColour(c);g.fillRoundedRectangle(r.toFloat(),5);};
  auto label=[&](String s,int x,int y,int w,Colour c,float h=14,int just=Justification::centredLeft){
   g.setColour(c);g.setFont(Font(FontOptions(h,Font::bold)));g.drawText(s,x,y,w,21,just);};
  auto cell=[&](int i,int x,int y,int w,Colour c,String title={}){
    auto s=F::spec[i];Rectangle<int> b{x,y,w,48};rect[i]=b;box(b,dark);
    label(title.isEmpty()?String(s.name):title,x+8,y+1,w-12,muted,12);
    String val=*s.options?opts(i)[int(p[i])]:String(p[i],(i==F::hz||i==F::smooth||i==F::decay)?1:0)+String::fromUTF8(s.unit);
    if((i==F::toneLo||i==F::toneHi)&&p[i]>=1000)val=String(p[i]/1000.,1)+"k";
    label(val,x+8,y+21,w-12,c,15);
    g.setColour(c);if(*s.options)g.fillPath([&]{Path a;a.addTriangle(x+w-15,y+11,x+w-7,y+11,x+w-11,y+15);return a;}());
    else g.fillRect(x+4,y+45,int((w-8)*param(i)->getValue()),2);
  };
  g.fillAll(bg);
  for(int i=0;i<6;i++){g.setColour(mint);g.fillRoundedRectangle(18+i*6,11+2*i,3,33-4*i,1);}
  label("C O A S T   F L O W",70,17,210,text,20);
  label("PHASE LOOM",287,18,140,muted,13);
  label(String(f.bpm.load(),1)+" BPM",598,18,100,muted);
  label("ENV   "+String(int(f.value*100))+"%",701,18,95,mint);
  rect[F::fire]={808,10,108,35};box(rect[F::fire],mint);label("FIRE",808,17,108,bg,15,Justification::centred);
  box({14,56,340,308},panel);box({361,56,557,308},panel);
  label("CLOCK",26,64,125,mint);int mode=int(p[F::mode]);
  label(mode==3?"Note "+String(f.note.load()):"Trigger and timing",168,64,171,muted,12,Justification::centredRight);
  cell(F::mode,24,92,156,mint);
  if(mode!=3)cell(F::source,186,92,157,mint);
  else label("MIDI note-on",192,106,140,mint);
  if(mode==2){
   cell(F::base,24,147,100,sky);cell(F::steps,130,147,95,sky);cell(F::swing,231,147,112,sky);
   for(int i=0;i<8;i++){
    int x=24+i*40;rect[F::count0+i]={x,202,38,149};
    for(int j=0;j<6;j++){
     bool selected=j==int(p[F::count0+i]);auto col=i<p[F::steps]?mint:muted;
     box({x,202+j*25,37,23},selected?col:dark);
     label(opts(F::count0+i)[j],x,203+j*25,37,selected?bg:muted,13,Justification::centred);
    }
   }
  }else{
   if(mode==3){
    cell(F::span,24,147,156,sky);cell(F::vel,186,147,157,sky);
    cell(F::key,24,202,156,sky);
    label("Higher keys shorten hits.",26,267,295,muted);
    label("Each note plays one envelope.",26,294,295,muted);
   }else{
    cell(F::timing,24,147,100,mint);cell(p[F::timing]?F::hz:F::rate,130,147,95,mint);cell(F::feel,231,147,112,mint);
    if(!mode){cell(F::span,24,202,156,coral);cell(F::every,186,202,157,coral);cell(F::bend,24,257,156,coral);}
    cell(F::swing,186,257,157,sky);
    if(p[F::source]==1||p[F::source]==5)cell(F::threshold,24,310,156,violet);
    else label(mode?"Cycle follows the song grid.":"Every sets the Cycle restart interval.",24,322,316,muted,13);
   }
  }
  label("ENVELOPE",375,64,113,coral);label("Drag the dot to change skew and curve",520,64,378,muted,12,Justification::centredRight);
  auto graph=[&](Rectangle<int> b,bool single){
   box(b,dark);g.setColour(Colour(0xff40444c));
   int w=b.getWidth(),x=b.getX(),y=b.getY(),h=b.getHeight();
   for(int i=1;i<16;i++)g.drawVerticalLine(x+i*w/16,y,y+h);
   for(int i=1;i<=3;i++)g.drawHorizontalLine(y+i*h/4,x,x+w);
   double bar=f.bar.load(),bpm=f.bpm.load(),len=p.length(bar),dur=len;
   if(mode==1)dur=6/p.speed(bpm);
   if(mode==2)dur=p[F::steps]*(p[F::base]==4?bar:std::ldexp(.25,int(p[F::base])));
   double period=mode==3?len:mode==2?dur/p[F::steps]:1/p.speed(bpm);
   Path path;
   for(int i=0;i<=w*4;i++){
    double u=i/(w*4.),val=single?p.pulse(u,period*60/bpm):p.pattern(u*dur/len,bpm,bar);
    float xx=x+u*w,yy=y+h-5-val*(h-10);if(i)path.lineTo(xx,yy);else path.startNewSubPath(xx,yy);
   }
   auto col=single?coral:mint;g.setColour(col);g.strokePath(path,PathStrokeType(1.8f));path.lineTo(x+w,y+h);path.lineTo(x,y+h);path.closeSubPath();g.setColour(col.withAlpha(.09f));g.fillPath(path);
   if(single){g.setColour(violet);g.fillEllipse(float(x+w*p[F::skew]*.01-6),float(y+h*(.5-p[F::curve]/200)-6),12,12);}
   else if((mode==0||mode==3)&&f.progress<1){g.setColour(text);g.drawVerticalLine(x+int(f.progress*w),y,y+h);}
  };
  graph({376,92,524,74},false);graph(pad,true);
  int controls[]={F::units,p[F::units]?F::ms:F::width,F::skew,F::curve,F::shape,F::smooth,F::phase};
  for(int j=0;j<7;j++)cell(controls[j],372+77*j,303,73,coral,j==0?"Unit":"");
  Colour colors[]={coral,sky,mint,violet};String titles[]={"DRIVE","FILTER","VOLUME","REVERB"};
  int ids[]={F::input,F::filter,F::clip,F::decay};
  for(int j=0;j<4;j++){
   int x=14+227*j;auto c=colors[j];box({x,372,222,166},panel);label(titles[j],x+10,380,150,c);
   cell(ids[j],x+9,408,99,c);
   if(j==1)cell(F::res,x+113,408,100,c);
   else{
     g.setColour(c);Path path;
     for(int z=0;z<=94;z++){
      double y=std::pow(z/94.,std::exp2(-p[F::driveExp+3*j]/50));if(p[F::driveLo+3*j]>p[F::driveHi+3*j])y=1-y;
      if(p[F::driveLo+3*j]==p[F::driveHi+3*j])y=p[F::driveLo+3*j]*.01;
      if(z)path.lineTo(x+118+z,453-y*40);else path.startNewSubPath(x+118,453-y*40);
     }g.strokePath(path,PathStrokeType(1.7f));
   }
   for(int k=0;k<3;k++)cell(F::driveLo+3*j+k,x+9+69*k,476,66,c,k==0?"Min":k==1?"Max":"Curve");
  }
  label("Drag values vertically   /   Double-click to reset   /   Shape moves from triangle to sine to square",16,550,775,muted,13);
  cell(F::mix,807,540,109,mint);
 }
 void mouseDown(const MouseEvent& ev)override{
  if(pad.contains(ev.getPosition())){moving=-2;param(F::skew)->beginChangeGesture();param(F::curve)->beginChangeGesture();mouseDrag(ev);return;}
  for(int i=0;i<F::N;i++)if(rect[i].contains(ev.getPosition())){
   if(i==F::fire){f.pending=true;return;}
   if(i>=F::count0){set(i,jlimit(0,5,(ev.y-202)/25));return;}
   if(*F::spec[i].options){
    PopupMenu menu;auto a=opts(i);for(int j=0;j<a.size();j++)menu.addItem(j+1,a[j],true,j==int(p[i]));
    menu.showMenuAsync(PopupMenu::Options().withTargetComponent(this),[safe=SafePointer<View>(this),i](int n){if(safe&&n)safe->set(i,n-1);});return;
   }
   moving=i;start=param(i)->getValue();param(i)->beginChangeGesture();return;
  }
 }
 void mouseDoubleClick(const MouseEvent& ev)override{for(int i=0;i<F::count0;i++)if(rect[i].contains(ev.getPosition())&&!*F::spec[i].options)set(i,F::spec[i].def);}
 void mouseDrag(const MouseEvent& ev)override{
   if(moving==-2){change(F::skew,jlimit(1.,99.,(ev.x-376)*100./524));change(F::curve,jlimit(-100.,100.,100-(ev.y-174)*200./114));}
   else if(moving>=0)param(moving)->setValueNotifyingHost(jlimit(0.f,1.f,start-ev.getDistanceFromDragStartY()/(ev.mods.isShiftDown()?1400.f:170.f)));
 }
 void end(){if(moving>=0)param(moving)->endChangeGesture();if(moving==-2){param(F::skew)->endChangeGesture();param(F::curve)->endChangeGesture();}moving=-1;}
 void mouseUp(const MouseEvent&)override{end();}
};
AudioProcessorEditor* Flow::createEditor(){return new View(*this);}
}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Flow;}
