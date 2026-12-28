#include "Engine.h"
#include <cstdio>
#include <cassert>
using namespace ember;
int main(){
 for(int test=0;test<3;test++)for(int type=0;type<3;type++){
 Engine e;auto& p=e.target;p=preset(9);
 p[Bypass]=1;p[Spread]=p[Vel]=p[Track]=0;p[Gain]=-4;p[R]=.085;p[A]=.006;p[WaveA]=0;
 if(test==0){p[CoreA]=type;p[WaveA]=8;p[Width]=.34;p[Drift]=.68;}
 if(test==1){p[Cut]=880;p[Res]=.72;p[Model]=type;p[Drive]=.48;p[Gain]=-6;}
 if(test==2){
 p=preset(type==0?2:type==1?1:5);p[Bypass]=1;p[A]=.022;p[R]=.14;p[FA]=.12;p[Drive]=.54;p[Cut]=410;p[Res]=.58;p[Spread]=0;
 }
 e.prepare(48000);e.update();
 int notes[]={33,45,52,57,64,69,76,81};double rms=0;float peak=0;
 for(int i=0;i<192000;i++){
 int k=i/24000;if(i%24000==0)e.note(notes[k],.92f);if(i%24000==18300)e.note(notes[k],0);
 float o[2];e.render(o);float fade=std::min(1.f,(192000-i)/1200.f);
 for(auto& x:o){assert(std::isfinite(x));x*=fade;peak=std::max(peak,std::abs(x));rms+=x*x;}
 fwrite(o,sizeof o,1,stdout);
 }
 fprintf(stderr,"%d %d %.4f %.4f\n",test,type,std::sqrt(rms/384000),peak);
 }
}
