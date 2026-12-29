#include "Engine.h"
#include <cassert>
#include <cstdio>
using namespace ember;
int main(){
 for(int i=0;i<13;i++)for(int k=0;k<Count;k++){
 auto v=preset(i)[k];assert(v>=specs[k].lo&&v<=specs[k].hi);}
 for(int rate:{48000,44100,96000,32000}){
 Engine e;e.target=preset(12);e.prepare(rate);e.update();float o[2];
 for(int j=0;j<4;j++){
 double sum=0,side=0;float peak=0;
 for(int n:{48,55,62,65})if(n==48||j>1)e.note(n,j==0?.48f:j==1?1.f:.83f);
 for(int i=0;i<rate*2;i++){
 if(i==rate*5/4)for(int n:{48,55,62,65})e.note(n,0);
 if(j==3)e.wheel=e.pressure=std::min(1.f,1.1f*i/rate);
 e.render(o);
 for(float x:o){assert(std::isfinite(x));sum+=x*x;peak=std::max(peak,std::abs(x));}
 side+=std::abs(o[0]-o[1]);
 if(rate==48000)fwrite(o,4,2,stdout);
 }
 assert(side>1&&peak>.01f);fprintf(stderr,"%d %d rms %.4f peak %.4f\n",rate,j,sqrt(sum/(4*rate)),peak);
 }
 e.target[Cut]=20000;e.target[Res]=1;e.target[Loop]=.8;e.target[Grit]=1;e.target[Drive]=1;e.target[Trim]=18;
 for(int n=0;n<20;n++){e.note(n+50,1);for(int i=0;i<2000;i++){e.render(o);assert(std::isfinite(o[0]+o[1]));}}
 for(auto& v:e.voices)assert(v.on);
 for(int n=0;n<20;n++)e.note(n+50,0);
 for(int i=0;i<rate*2;i++)e.render(o);
 assert(std::abs(o[0])+std::abs(o[1])<.0001f);
 }}
