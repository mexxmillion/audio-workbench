#include "Plugin.cpp"
int main(){
 ScopedJuceInitialiser_GUI gui;Fx f;
 f.setRateAndBufferSizeDetails(48000,256);f.prepareToPlay(48000,256);
 {Panel p(f);FileOutputStream stream(File::getCurrentWorkingDirectory().getChildFile(String(JucePlugin_Name)+".png"));stream.setPosition(0);stream.truncate();PNGImageFormat().writeImageToStream(p.createComponentSnapshot(p.getLocalBounds()),stream);}
 for(int rate:{44100,48000,96000})for(int k=0;k<10;k++){
 f.recall(k);MemoryBlock m;f.getStateInformation(m);f.recall((k+1)%10);f.setStateInformation(m.getData(),m.getSize());if(f.preset!=k)return 2;
 for(int i=0;i<N;i++)if(abs(f.param[i]->load()-bank[k][i])>.1f)return 4;
 f.prepareToPlay(rate,256);AudioBuffer<float>b(2,256);MidiBuffer midi;double energy=0;int first=-1;
 for(int n=0;n<rate*4;n+=256){b.clear();if(!n)for(int c=0;c<2;c++)b.setSample(c,0,.5);f.processBlock(b,midi);
 for(int i=0;i<256;i++)for(int c=0;c<2;c++){float x=b.getSample(c,i);if(!std::isfinite(x)||abs(x)>1)return 3;if(n+i){energy+=x*x;if(first<0&&abs(x)>1.e-6)first=n+i;}}}
 printf("%d %d %.6f %d\n",rate,k,energy,first);if(energy<1.e-9)return 5;
 }return 0;}
