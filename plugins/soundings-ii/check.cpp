#include "Plugin.cpp"
int main(){
 ScopedJuceInitialiser_GUI gui;Fx f;
 f.setRateAndBufferSizeDetails(48000,256);f.prepareToPlay(48000,256);
 {Panel p(f);for(int page=0;page<3;page++){p.showPage(page);FileOutputStream stream(File::getCurrentWorkingDirectory().getChildFile(String(JucePlugin_Name)+String(page)+".png"));stream.setPosition(0);stream.truncate();PNGImageFormat().writeImageToStream(p.createComponentSnapshot(p.getLocalBounds()),stream);}}
 for(int rate:{44100,48000,96000})for(int k=0;k<16;k++){
 f.recall(k);MemoryBlock m;f.getStateInformation(m);f.recall((k+1)%10);f.setStateInformation(m.getData(),m.getSize());if(f.preset!=k)return 2;
 for(int i=0;i<N;i++)if(abs(f.param[i]->load()-bank[k][i])>.1f)return 4;
 f.prepareToPlay(rate,256);AudioBuffer<float>b(2,256);MidiBuffer midi;double energy=0;int first=-1;
 for(int n=0;n<rate*4;n+=256){b.clear();if(!n)for(int c=0;c<2;c++)b.setSample(c,0,.5);f.processBlock(b,midi);
 for(int i=0;i<256;i++)for(int c=0;c<2;c++){float x=b.getSample(c,i);if(!std::isfinite(x)||abs(x)>1)return 3;if(n+i){energy+=x*x;if(first<0&&abs(x)>1.e-6)first=n+i;}}}
 printf("%d %d %.6f %d\n",rate,k,energy,first);if(energy<1.e-9)return 5;
 }
 auto set=[&](int i,float value){auto*q=f.state.getParameter(specs[i].name);q->setValueNotifyingHost(q->convertTo0to1(value));};
 f.recall(0);set(13,3);set(14,2);set(15,6);set(26,1);set(27,1);set(29,0);
 f.prepareToPlay(48000,256);MidiBuffer midi;
 for(int j=0;j<51;j++){AudioBuffer<float>b(2,480);b.clear();f.processBlock(b,midi);if((j==4||j==50)&&f.gate<.99)return 8;if(j==14&&f.gate>.01)return 9;}
 set(13,1);set(14,0);set(25,50);f.reset();
 for(int j=0;j<10;j++){AudioBuffer<float>b(2,480);b.clear();if(j==0)b.setSample(0,0,.8);f.processBlock(b,midi);if(j==3&&f.gate<.99)return 10;if(j==7&&f.gate>.01)return 11;}
 puts("Pulse and input hold passed");return 0;}
