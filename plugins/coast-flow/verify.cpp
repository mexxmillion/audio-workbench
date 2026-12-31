#include "Engine.h"
#include "MaxTempo.h"
#include <cassert>
#include <iostream>
using namespace flow;
double tone(int filterType,double freq,double fc=1000,double r=12){
 Engine e;e.prepare(48000);e.p[filter]=filterType;e.p[toneHi]=fc;e.p[res]=r;e.begin(120,4,false,0);
 double power=0;
 for(int i=0;i<24000;i++){
  double a=sin(i*6.283185307179586*freq/48000),b=a;
  e.tick(a,b);assert(a==b&&std::isfinite(a));if(i>=12000)power+=a*a;
 }
 return sqrt(power/6000);
}
int main(){
 for(double sr:{44100.,48000.,96000.})for(double raw:{125.,sr*60/125}){
   Engine lfo;lfo.prepare(sr);lfo.p[mode]=1;lfo.p[rate]=7;lfo.p[source]=1;
   lfo.begin(maxTempo(raw,sr,120),4,false,0);
   int last=-1,count=0;bool prev=lfo.env>.5;
   for(int i=0;i<int(sr*5);i++){
     double l=.2,r=.2;lfo.tick(l,r);
     if(!prev&&lfo.env>.5){
       if(last>=0)assert(std::abs((i-last)-sr*1.92)<=1);
       count++;last=i;
     }
     prev=lfo.env>.5;
   }
   assert(count==3);
 }
 std::cout<<"125 BPM Max input, 1/1 at 1.92 seconds passed"<<std::endl;
 for(int j=1;j<=7;j++){
  double low=tone(j,100),mid=tone(j,1000),high=tone(j,8000);
  std::cout<<"filter "<<j<<" 100/1000/8000 Hz gain "<<low<<" "<<mid<<" "<<high<<std::endl;
  if(j==1||j==5)assert(low>.89&&high<.03);
  if(j==2||j==6)assert(high>.89&&low<.03);
  if(j==3||j==7)assert(mid>5*std::max(low,high));
  if(j==4)assert(mid>10*tone(j,500));
 }
 assert(tone(1,1000,1000,75)>tone(1,1000,1000,0)*1.5);
 assert(tone(1,2000,8000)>50*tone(1,2000,200));
 Engine e;e.prepare(48000);e.p[driveHi]=100;e.p[input]=18;e.begin(120,4,false,0);
 double x=.1,y=.1;e.tick(x,y);assert(x>.5&&x<1);
 e.p[driveHi]=0;e.p[clip]=1;x=y=2;e.tick(x,y);assert(x<1&&x>.9);
 e.p[clip]=0;e.p[ampHi]=-6;x=y=1;e.tick(x,y);assert(std::abs(x-.501187)<.00001);
 e.p[ampHi]=0;e.p[roomHi]=100;x=y=1;e.tick(x,y);e.p[roomHi]=0;
 double early=0,late=0;
 for(int i=0;i<192000;i++){x=y=0;e.tick(x,y);if(i<24000)early+=x*x;else if(i>168000)late+=x*x;}
 assert(early>.01&&late<early*.001);
 std::cout<<"drive, clip, level, reverb energy "<<early<<" -> "<<late<<std::endl;
 for(int sr:{44100,48000,96000})for(int feelMode:{0,1,2})for(int timingMode:{0,1,2}){
   e.prepare(sr);e.p[mode]=1;e.p[rate]=3;e.p[timing]=timingMode;e.p[feel]=feelMode;
   e.p[hz]=timingMode==1?7.:7.96;
   double cycles=timingMode==1?42:(timingMode==2&&feelMode!=0?47.76:(feelMode==0?48:feelMode==1?72:32));
   int pulses=0;bool wasHigh=false;
   for(int i=0;i<sr*6;i++){
     if(i%513==0)e.begin(120,4,true,2.*i/sr);
     x=y=.25;e.tick(x,y);if(!wasHigh&&e.env>.5)pulses++;wasHigh=e.env>.5;
   }
   assert(pulses==int(ceil(cycles)));
 }
 // Dotted durations stay in beats even when the meter changes.
 for(int i=0;i<7;i++){
   Params q;q[span]=9+i;q[every]=5+i;q[base]=5+i;
   double beats=6./(64>>i);
   assert(q.length(3)==beats&&q.cycleLength(4)==beats&&q.stepLength(5)==beats);
 }
 e.prepare(48000);e.p[span]=12;e.p[every]=9;e.begin(120,4,true,0);
 int restarts=0;
 for(int i=0;i<144000;i++){
   x=y=.1;e.tick(x,y);
   if(e.age<.00005)restarts++;
   if(i%36000==23000)assert(e.env==1);
 }
 assert(restarts==4);
 // Verify the snap boundary independently of pulse counts.
 Params settings;
 settings[timing]=2;settings[hz]=7.9;assert(settings.grid(120)&&settings.speed(120)==4);
 settings[hz]=7.6;assert(!settings.grid(120)&&settings.speed(120)==3.8);
 for(int i=0;i<3;i++){
   settings[feel]=i;settings[hz]=(i==0?8.:i==1?12.:16./3)*1.01;
   assert(settings.grid(120));
 }
 e.prepare(48000);e.p[mode]=2;e.p[base]=2;e.p[steps]=2;
 e.p[count0]=5;e.p[count0+1]=1;e.begin(120,4,true,0);
 int rises=0;bool high=false;
 for(int i=0;i<48000;i++){
   x=y=1;e.tick(x,y);if(!high&&e.env>.5)rises++;high=e.env>.5;
   if(i==23999)assert(rises==8);
 }
 assert(rises==10);
 for(int t:{1,2}){
   e.prepare(48000);e.p[mode]=1;e.p[timing]=t;e.p[hz]=7.3;
   for(int i=0;i<48000;i++){
    if(i==0||i==17301)e.begin(i==0?120:131,4,true,i/24000.);
    x=y=1;e.tick(x,y);
   }
   assert(std::abs(e.freePhase-1.3)<1e-7);
 }
 e.prepare(48000);e.p[mode]=0;e.begin(120,4,true,0);
 for(int i=0;i<120000;i++){x=y=1;e.tick(x,y);}
 assert(e.env==1);e.begin(120,4,false,5);x=y=1;e.tick(x,y);
 e.begin(120,4,true,.5);e.tick(x,y);assert(std::abs(e.age-.5)<.001);
 e.prepare(48000);e.p[source]=2;e.p[mode]=3;e.p[vel]=100;e.p[span]=1;e.begin(120,4,false,0);e.midi(60,.5);
 double peak=0;for(int i=0;i<24000;i++){x=y=1;e.tick(x,y);peak=std::max(peak,e.env);}
 assert(peak>.49&&peak<=.5&&e.env<.001);
 std::cout<<"Sync, Free, Auto, all feels, tempo change, transport restart and MIDI passed"<<std::endl;
}
