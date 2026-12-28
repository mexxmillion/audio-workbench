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
 puts("Pulse and input hold passed");
 f.recall(1);set(0,100);set(31,0);
 double energy[2]={};
 for(int pass=0;pass<2;pass++){
 set(23,0);f.reset();
 for(int j=0;j<1100;j++){AudioBuffer<float>b(2,480);b.clear();if(j==0)b.setSample(0,0,.8);if(j==40)set(23,1);
 f.processBlock(b,midi);if(j>=100&&j<300||j>=900)for(int i=0;i<480;i++)for(int c=0;c<2;c++){float x=b.getSample(c,i);if(!std::isfinite(x))return 13;energy[j>=900]+=x*x;}}
 }
 double db=10*log10(energy[1]/energy[0]);printf("Freeze change %.4f dB\n",db);if(!(abs(db)<.5))return 14;
 std::vector<float> samples;
 for(int pass=0;pass<2;pass++){f.recall(1);f.reset();int index=0;
 for(int j=0;j<200;j++){AudioBuffer<float>b(2,480);b.clear();if(j==0)b.setSample(0,0,.5);f.processBlock(b,midi);
 for(int i=0;i<480;i++){if(!pass)samples.push_back(b.getSample(1,i));else if(samples[index++]!=b.getSample(1,i))return 15;}}}
 puts("Exact repeat passed");
 auto in=fopen("input.raw","rb");if(!in)return 16;std::vector<float>dry(384000);fread(dry.data(),4,dry.size(),in);fclose(in);
 auto out=fopen("listen.raw","wb");
 for(int k:{-1,5,1,4,8,15}){f.recall(jmax(0,k));set(0,k<0?0:56);f.reset();
 for(int j=0;j<500;j++){AudioBuffer<float>b(2,480);b.clear();if(j<400)for(int i=0;i<480;i++)for(int c=0;c<2;c++)b.setSample(c,i,dry[960*j+2*i+c]);if(k==15&&j==140)set(23,1);if(k==15&&j==400)set(23,0);
 f.processBlock(b,midi);for(int i=0;i<480;i++)for(int c=0;c<2;c++){float x=b.getSample(c,i)*jmin(1.f,(240000-j*480-i)/16000.f);fwrite(&x,4,1,out);}}}fclose(out);return 0;}
