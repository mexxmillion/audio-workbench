#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include <iostream>
using namespace juce;
AudioProcessor* JUCE_CALLTYPE createPluginFilter();
int main(){
 ScopedJuceInitialiser_GUI init;
 std::unique_ptr<AudioProcessor> p(createPluginFilter());
 p->prepareToPlay(48000,256);
 std::unique_ptr<AudioProcessorEditor> view(p->createEditor());
 for(int mode=0;mode<4;mode++){
  p->getParameters()[0]->setValueNotifyingHost(mode/3.f);
  auto snap=view->createComponentSnapshot(view->getLocalBounds());
  FileOutputStream stream(File::getCurrentWorkingDirectory().getChildFile("Flow"+String(mode)+".png"));stream.setPosition(0);stream.truncate();
  PNGImageFormat().writeImageToStream(snap,stream);
 }
 MemoryBlock b;p->getStateInformation(b);p->getParameters()[0]->setValueNotifyingHost(0);p->setStateInformation(b.getData(),b.getSize());
 if(p->getParameters()[0]->getValue()!=1)return 7;
 for(int mode=0;mode<4;mode++){
  flow::Engine e;e.prepare(48000);e.p[flow::mode]=mode;if(mode==3)e.p[flow::span]=1;e.begin(120,4,true,0);
  int dips=0;bool low=mode!=0;
  for(int i=0;i<192000;i++){
   double a=1,b=1;if(mode==3&&i%48000==0)e.midi(60,1);
   e.tick(a,b);
   if(!std::isfinite(a)||a!=b||a<0||a>1.00001){std::cerr<<i<<" "<<a<<" "<<b<<" "<<e.env<<std::endl;return 1;}
   if(i>97000&&!mode&&a!=1)return 2;
   if(e.env<.5&&!low)dips++;
   low=e.env<.5;
  }
  std::cout<<mode<<" dips "<<dips<<std::endl;
  int expect[]={22,128,25,4};if(dips!=expect[mode])return 3;
 }
 for(int filter=0;filter<5;filter++){
  flow::Engine e;e.prepare(44100);e.p[flow::filter]=filter;e.p[flow::res]=90;e.p[flow::driveHi]=80;e.p[flow::roomLo]=85;e.p[flow::decay]=9;e.begin(126,3,true,0);
  for(int i=0;i<500000;i++){double a=.1*sin(i*.05),b=.1*cos(i*.11);e.tick(a,b);if(!std::isfinite(a+b)||std::abs(a)>10)return 5;}
 }
}
