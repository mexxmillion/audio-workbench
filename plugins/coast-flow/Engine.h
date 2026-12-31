#pragma once
#include "spec.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <vector>
#include <array>
namespace flow {
inline double sat(double x){return std::clamp(x,0.,1.);}
inline double fract(double x){return x-std::floor(x);}
inline double ease(double t){t=sat(t);return t*t*(3-2*t);}
struct Params {
 double v[N];
 Params(){for(int i=0;i<N;i++)v[i]=spec[i].def;}
 double& operator[](int i){return v[i];}
 double operator[](int i)const{return v[i];}
 double range(int i,double e)const{
   double t=std::pow(sat(e),std::exp2(-v[i+2]/50));
   if(i==ampLo){
     auto amp=[](double x){return x<=-80?0.:std::pow(10.,x/20);};
     return amp(v[i])*(1-t)+amp(v[i+1])*t;
   }
   return i==toneLo?v[i]*std::pow(v[i+1]/v[i],t):v[i]+t*(v[i+1]-v[i]);
 }
 double pulse(double f,double seconds)const{
   double w=v[units]?sat(v[ms]*.001/std::max(1.e-7,seconds)):v[width]*.01;
   double t=fract(f+v[phase]/360)/std::max(.0001,w);
   if(t>=1)return 0;
   double peak=v[skew]*.01;
   double a=t<peak?t/peak:(1-t)/(1-peak);
   a=std::pow(sat(a),std::exp2(-v[curve]/34));
   double s=v[shape]*.01,b=.5-.5*std::cos(a*3.14159265359);
   return s<0?b+(a-b)*(-s):b+(ease(a*(1+15*s))-b)*s;
 }
 double nearestDivision(double bpm)const{
   double div=std::ldexp(32.,-int(v[rate]))*(v[feel]==1?1.5:v[feel]==2?2./3:1.);
   return div*std::exp2(std::round(std::log2(v[hz]*60/(bpm*div))));
 }
 bool grid(double bpm)const{
   return v[timing]==0||(v[timing]==2&&std::abs(v[hz]*60/(bpm*nearestDivision(bpm))-1)<.035);
 }
 double speed(double bpm)const{
   double freq=bpm/60;
   double div=std::ldexp(32.,-int(v[rate]))*(v[feel]==1?1.5:v[feel]==2?2./3:1.);
   if(v[timing]==0)return div;
   double h=v[hz]/freq;
   if(v[timing]==2){
      double nearest=nearestDivision(bpm);
      if(std::abs(h/nearest-1)<.035)return nearest;
   }
   return h;
 }
 // Max appends dotted 1/64 through 1/1 after each original menu.
 static double dotted(int index){return std::ldexp(6./64,index);}
 double length(double bar)const{
   int n=int(v[span]);
   return n>=9?dotted(n-9):n<4?std::ldexp(.25,n):std::ldexp(bar,n-5);
 }
 double cycleLength(double bar)const{
   int n=int(v[every]);return n>=5?dotted(n-5):std::ldexp(bar,n-1);
 }
 double stepLength(double bar)const{
   int n=int(v[base]);return n>=5?dotted(n-5):n==4?bar:std::ldexp(.25,n);
 }
 double swingAt(double t)const{
    double s=1+v[swing]*.005,x=2*fract(t*.5);
    return x<s?x/s:(x-s)/(2-s);
 }
 double pattern(double t,double bpm,double bar,double ratio=1)const{
    double beats=length(bar)*t,per=speed(bpm)*ratio;
    if(v[mode]==3)return t>=1?0:pulse(t,length(bar)*60/bpm);
    if(v[mode]==0){
      if(t>=1)return 1;
      double k=std::exp2(v[bend]/50),n=length(bar)*per*(1-std::pow(1-t,k+1))/(k+1);
      return 1-(1-pulse(swingAt(n),60/(bpm*per*std::max(.001,std::pow(1-t,k)))))*ease((1-t)/.23);
    }
    if(v[mode]==2){
      constexpr int pulses[]={1,2,3,4,6,8};
      double size=stepLength(bar),pos=beats/size;
      int idx=int(std::floor(pos))%int(v[steps]);
      int n=pulses[int(v[count0+idx])];
      return pulse(swingAt(fract(pos)*n),size*60/(bpm*n));
    }
    return pulse(swingAt(beats*per),60/(bpm*per));
 }
};
struct Delay {
 std::vector<double> buf;int pos=0;
 void init(int n){buf.assign(n,0.);pos=0;}
 double get(int samples=0){int i=pos-samples;return buf[i<0?i+int(buf.size()):i];}
 void push(double v){buf[pos]=v;if(++pos==int(buf.size()))pos=0;}
};
struct Engine {
 Params p;
 double sr=48000,bpm=120,bar=4,age=1e6,clock=0,previous=0,level=0,env=1,velocity=1,ratio=1,hit=0;
 bool playing=false,was=false,armed=true,fireDown=false;
 int oldMode=-1,oldSource=-1,oldFilter=-1;
 double freePhase=0;
 double ic1[4]{},ic2[4]{},damp[4]{},feedback[4]{},glide=1;
 Delay room[4],comb[2];
 void prepare(double sampleRate){
    *this=Engine();sr=sampleRate;
    double seconds[]={.0297,.0371,.0411,.0437};
    for(int i=0;i<4;i++)room[i].init(int(sr*seconds[i])|1);
    for(auto& d:comb)d.init(int(sr/25)+4);
 }
 void begin(double tempo,double meter,bool play,double ppq){
   bpm=std::clamp(tempo,10.,999.);bar=std::clamp(meter,.25,128.);
   playing=play;
   if(std::isfinite(ppq))clock=ppq;
   if(oldMode!=p[mode]||oldSource!=p[source]){
     if(oldMode==-1&&p[mode]!=0&&(p[source]==0||p[mode]==3))env=0;age=1e6;freePhase=0;armed=true;level=0;was=false;ratio=velocity=1;
     oldMode=int(p[mode]);oldSource=int(p[source]);
   }
   if(oldFilter!=p[filter]){oldFilter=int(p[filter]);for(int i=0;i<4;i++)ic1[i]=ic2[i]=0;}
   if((p[fire]&&!fireDown)||(play&&!was&&p[source]==3))trigger();
   fireDown=p[fire]>0;
   for(int i=0;i<4;i++)feedback[i]=std::pow(.001,room[i].buf.size()/(sr*p[decay]));
 }
 void trigger(int note=60,double strength=1){
   age=0;freePhase=0;velocity=1-p[vel]*.01*(1-strength);ratio=std::exp2((note-60)*p[key]/1200.);
 }
 void midi(int note,double strength){if(strength>0&&(p[source]==2||p[mode]==3))trigger(note,strength);}
 void tick(double& l,double& r,double side=0){
   double delta=bpm/(60*sr),len=p.length(bar),period=p.cycleLength(bar);
   bool wind=p[mode]==0,one=p[mode]==3;
   if(!one && (p[source]==1||p[source]==5)){
     double a=p[source]==5?side:std::max(std::abs(l),std::abs(r));
     level=std::max(a,level*std::exp(-1/(.012*sr)));
     double thresholdGain=std::pow(10.,p[threshold]/20);
     if(armed&&level>=thresholdGain){trigger();armed=false;}
     if(level<thresholdGain*.5)armed=true;
   }
   if(playing && !one && p[source]==0){
     double pos=std::max(0.,clock+1.e-9);
     if(!was||std::abs(clock-previous-delta)>2.5*delta){
       age=wind?std::fmod(pos,period):pos;
       if(!was)freePhase=0;
     }else if(wind&&std::floor(pos/period)!=std::floor((previous+1.e-9)/period))trigger();
     else if(!wind)age=pos;
   }
   previous=clock;was=playing;if(playing)clock+=delta;
   double target=one?0:1;
   if(age<1.e5){
     double t=age/len*(one?ratio:1);
     if(p[mode]==1){
       // Integrate unsynced Hz in seconds. Keep two cycles for swing.
       double per=p.speed(bpm)*ratio;
       if(p.grid(bpm))freePhase=std::fmod(age*per,2.);
       target=p.pulse(p.swingAt(freePhase),60/(bpm*per));
       freePhase+=delta*per;
       if(freePhase>=2)freePhase-=2;
     }else target=p.pattern(t,bpm,bar,ratio);
     target=one?target*velocity:1-(1-target)*velocity;
     age+=delta;
     if((wind||one)&&t>=1)age=1e6;
   }
   if(!playing&&p[source]==0&&!wind&&!one){age=1e6;target=1;}
   env+=(target-env)*(1-std::exp(-1000/(sr*p[smooth])));
   if(std::abs(target-env)<1.e-9)env=target;
   double x[2]={l,r},gain=p.range(ampLo,env);

   double drive=p.range(driveLo,env)*.01,boost=std::pow(10.,p[input]/20);
   double cutoff=std::min(sr*.43,p.range(toneLo,env)),g=std::tan(3.14159265*cutoff/sr),k=1.41-1.35*p[res]/100;
   for(int i=0;i<2;i++){
      double a=x[i];
      if(drive>0)a+=drive*(std::tanh(a*boost)-a);
      if(p[filter]==4){
        double n=sr/cutoff;int j=int(n);
        double delayed=comb[i].get(j)+(n-j)*(comb[i].get(j+1)-comb[i].get(j));
        comb[i].push(a+delayed*p[res]*.01);a=.6*(a+delayed);
      }else if(p[filter]>0){
        int type=int(p[filter]),stages=type>=5?2:1;
        if(stages==2)type-=4;
        for(int j=i;j<2*stages;j+=2){
          double damping=stages==2?std::max(.65,k):k;
          double band=(ic1[j]+g*(a-ic2[j]))/(1+g*(g+damping)),low=ic2[j]+g*band;
          ic1[j]=2*band-ic1[j];ic2[j]=2*low-ic2[j];
          a=type==1?low:type==2?a-damping*band-low:band;
        }
      }
      x[i]=a*gain;
   }
   double send=p.range(roomLo,env)*.01,sum=0;
   for(int i=0;i<4;i++){damp[i]+=.68*(room[i].get()-damp[i]);sum+=damp[i]*.5;}
   for(int i=0;i<4;i++)room[i].push((i<2?1:-1)*x[i%2]*send*.37+(sum-damp[i])*feedback[i]);
   x[0]+=(damp[0]+damp[3]);x[1]+=(damp[1]+damp[2]);
   if(p[clip])for(auto& y:x)y=std::tanh(y);
   double wet=p[mix]*.01;l=l*(1-wet)+x[0]*wet;r=r*(1-wet)+x[1]*wet;
 }
};
}
