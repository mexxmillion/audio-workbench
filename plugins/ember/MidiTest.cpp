#include "Engine.h"
#include <cassert>
#include <cstdio>
using namespace ember;
std::vector<float> render(int index,float depth,int note,float velocity,float pressure=0,float wheel=0){
 Engine e;auto p=preset(0);p[Bypass]=1;p[OnMatrix]=0;p[WaveA]=1;p[Cut]=720;p[Env]=2;p[A]=p[FA]=.028;p[D]=p[FD]=.06;p[R]=p[FR]=.13;
 p[S]=p[FS]=.55;p[index]=depth;e.target=p;e.prepare(48000);e.update();e.pressure=pressure;e.wheel=wheel;e.note(note,velocity);
 std::vector<float> samples;
 for(int i=0;i<20000;i++){if(i==11500)e.note(note,0);float pair[2];e.render(pair);assert(std::isfinite(pair[0]));samples.push_back(pair[0]);}
 return samples;
}
int main(){
 auto neutral=render(KeyMap,0,60,64.f/127);
 for(int i=VelocityMap;i<StackMode;i++){
 assert(render(i,.6f,60,64.f/127)==neutral);
 int n=i>=KeyMap?72:60;float v=i>=KeyMap?64.f/127:.91f;
 auto up=render(i,.55f,n,v),down=render(i,-.55f,n,v);double error=0;
 for(int k=0;k<up.size();k++)error+=std::abs(up[k]-down[k]);
 assert(error>.001);
 }
 for(int id:{PressureCut,PressureLevel,WheelCut,WheelVib,Touch}){
    bool wheel=id==WheelVib||id==WheelCut;
    auto play=[&](float pressure,float cc1){return render(id,.75f,60,64.f/127,pressure,cc1);};
    assert(play(0,0)==neutral);
    assert(play(wheel, !wheel)==neutral);
    auto active=play(!wheel,wheel);
    double delta=0;
    for(size_t i=0;i<active.size();++i)delta+=std::abs(active[i]-neutral[i]);
    assert(delta>.01);
 }
 puts("Pressure and wheel paths respond to their own controller and leave neutral notes unchanged.");
 puts("All 28 MIDI performance depths changed audio and left neutral notes unchanged.");
}
