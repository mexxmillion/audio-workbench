#include "Engine.h"
#include <cstdio>
#include <cassert>
using namespace ember;
int main(){
 Engine e;float o[2];
 for(int j=0;j<10;j++){
 e.target=preset(j);e.prepare(48000);e.update();
 double rms=0;float peak=0;
 for(int i=0;i<48000*5;i++){
 if(i==0||i==72000){int shift=i?5:0;for(int n:{45,52,60,64,71})if(!e.p[Mode]||n==45)e.note(n+shift,.84);}
 if(i==68000||i==145000)for(int n=0;n<128;n++)e.note(n,0);
 e.render(o);for(float x:o){assert(std::isfinite(x));rms+=x*x;peak=std::max(peak,std::abs(x));}
 if(j<9)fwrite(o,sizeof o,1,stdout);
 }
 fprintf(stderr,"%s %.3f %.3f\n",names[j],std::sqrt(rms/480000),peak);assert(rms>1);}
 for(int m=0;m<6;m++){
 e.target=preset(0);e.target[Model]=m;e.target[Drive]=1;e.target[Res]=1;e.prepare(44100);
 for(int n=40;n<52;n++)e.note(n,1);
 for(int i=0;i<88200;i++){e.target[Cut]=20*std::exp2(i/8820.f);e.render(o);for(auto& v:e.voices){for(float z:v.f.z)assert(std::isfinite(z)&&std::abs(z)<20);assert(std::isfinite(v.f.ic1));}}
 }
}
