#include "Engine.h"
#include <cstdio>
#include <cassert>
using namespace ember;
int main(){
 Engine e;float o[2];int tested=0;
 e.prepare(48000);
 puts("bank,mixer,filter,amp_env,filter_env,lfo_1,lfo_2,peak");
 for(int bank=1;bank<=3;bank++)for(int mix=0;mix<3;mix++)for(int model=0;model<3;model++)
 for(int a=0;a<3;a++)for(int b=0;b<3;b++)for(int c=0;c<3;c++)for(int d=0;d<3;d++){
 Patch p=preset(0);
 p[Bypass]=1;p[Bank]=bank;p[Mixer]=mix;p[Model]=model;p[StyleA]=a;p[StyleF]=b;p[Type1]=c;p[Type2]=d;
 p[OnL1]=p[OnL2]=1;p[Direct+20]=.4;p[Direct+24]=.25;p[JPwm]=2;p[PSat]=.3;p[DFm]=.07;
 p[DSlope]=a%2;p[JMode]=(a+b)%4;p[Loop]=.15;p[JHP]=c;p[DReleaseA]=d;p[JKeyF]=.6;p[PVelA]=.45;
 e.p=e.target=p;e.panic();e.update();e.note(42+a*12,.85);float peak=0;
 for(int i=0;i<3072;i++){if(i==2450)e.note(42+a*12,0);e.render(o);for(float y:o){assert(std::isfinite(y));if(i>20)peak=std::max(peak,std::abs(y));}}
 assert(peak>.0001f);tested++;printf("%d,%d,%d,%d,%d,%d,%d,%.6f\n",bank,mix,model,a,b,c,d,peak);
 }
 fprintf(stderr,"Verified %d combinations\n",tested);
 FILE* file=fopen("build/hybrid.raw","wb");assert(file);
 for(int patch:{10,11}){e.target=preset(patch);e.prepare(48000);e.update();
 for(int i=0;i<288000;i++){int j=i%120000;int offset=i<120000?0:5;
 if(i<240000&&(j==0||j==89000))for(int n:{45,52,60,64})e.note(n+offset,j==0?.8f:0.f);
 e.render(o);for(float& f:o)f*=std::min(1.f,(288000-i)/12000.f);fwrite(o,sizeof o,1,file);}
 }fclose(file);
}
