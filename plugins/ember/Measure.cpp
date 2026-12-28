#include "Engine.h"
#include <cstdio>
#include <cassert>
using namespace ember;
int main(){
 puts("filter,hz,input_peak,resonance,cutoff_hz,fundamental_gain_dB,h2_dBc,h3_dBc");
 for(int model=0;model<3;model++)
 for(float q:{0.f,.72f,.93f})for(float amp:{.05f,.5f,1.5f})
 for(int hz:{55,110,220,440,660,880,990,1100,1320,1760,3520,7040}){
 Filter f;double cs[3]{},sn[3]{};
 for(int i=-19200;i<96000;i++){
 double angle=tau*hz*i/96000;float y=f.tick(amp*sin(angle),tan(tau*.5*880/96000),q,model);
 assert(std::isfinite(y)&&std::abs(y)<10);
 if(i>=0)for(int j=0;j<3;j++){cs[j]+=cos((j+1)*angle)*y;sn[j]+=sin((j+1)*angle)*y;}
 }
 double m[3];for(int j=0;j<3;j++)m[j]=hypot(cs[j],sn[j])/48000;
 printf("%s,%d,%.2f,%.2f,880,%.2f,%.2f,%.2f\n",model==0?"Ladder":model==1?"OTA":"3320",hz,amp,q,20*log10(m[0]/amp),20*log10((m[1]+1e-12)/m[0]),20*log10((m[2]+1e-12)/m[0]));
 }
}
