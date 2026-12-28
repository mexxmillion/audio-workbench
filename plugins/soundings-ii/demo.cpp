#include "Plugin.cpp"
#include <cstdio>
int main(){
 ScopedJuceInitialiser_GUI gui;Fx f;f.setRateAndBufferSizeDetails(48000,256);
 FILE*file=fopen(JucePlugin_Name ".raw","wb");Random rand(123);
 for(int k:{-1,0,10,11,12}){
 f.recall(jmax(0,k));f.prepareToPlay(48000,256);MidiBuffer midi;
 auto*q=f.state.getParameter("Mix");q->setValueNotifyingHost(k==-1?0.f:.61f);
 for(int n=0;n<192000;n+=256){AudioBuffer<float>b(2,256);
 for(int i=0;i<256;i++){
 int m=(i+n)/12000;float t=((i+n)%12000)/48000.f;float x=0;
 if(m==0||m==3||m==6||m==8){
 if(VERB)x=.35f*((rand.nextFloat()*2-1)*expf(-24*t)+.6f*sinf(6.283185f*t*(185+140*expf(-80*t)))*expf(-30*t));
 else{float w=6.283185f*t*(m==0?220:m==3?329.628:m==6?440:493.883);x=.25f*(sinf(w)+.47f*sinf(2*w)+.25f*sinf(3*w)+.17f*sinf(5*w))*expf(-16*t)*(1-expf(-1200*t));}}
 for(int c=0;c<2;c++)b.setSample(c,i,x);}
 f.processBlock(b,midi);
 for(int i=0;i<256;i++)for(int c=0;c<2;c++){float x=b.getSample(c,i)*jmin(1.f,(192000-i-n)/12000.f);fwrite(&x,4,1,file);}
 }}fclose(file);}
