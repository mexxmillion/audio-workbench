// Read ms, pitch, velocity from stdin. Write mono float32 at 48 kHz.
#include <AudioToolbox/AudioToolbox.h>
#include <cstdio>
#include <cmath>
void check(OSStatus r){if(r){fprintf(stderr,"AU error %d\n",r);exit(1);}}
int main(){
 AudioComponentDescription d={'aumu','VtCr','Snds',0,0};
 auto c=AudioComponentFindNext(nullptr,&d);if(!c)return 2;
 AudioUnit u;check(AudioComponentInstanceNew(c,&u));
 AudioStreamBasicDescription format={48000,kAudioFormatLinearPCM,kAudioFormatFlagsNativeFloatPacked|kAudioFormatFlagIsNonInterleaved,4,1,4,2,32,0};
 check(AudioUnitSetProperty(u,kAudioUnitProperty_StreamFormat,kAudioUnitScope_Output,0,&format,sizeof(format)));
 check(AudioUnitInitialize(u));
 constexpr int n=128;
 float l[n],r[n];
 struct {UInt32 size;AudioBuffer buffers[2];} b={2,{{1,sizeof(l),l},{1,sizeof(r),r}}};
 AudioTimeStamp time{};time.mFlags=kAudioTimeStampSampleTimeValid;
 double ms;int pitch,v;
 auto read=[](double& t,int& p,int& vel){return scanf("%lf%d%d",&t,&p,&vel)==3?int(round(t*48)):9999999;};
 int next=read(ms,pitch,v);
 for(int i=0;i<48*4096;i+=n){
  while(next<i+n){
   check(MusicDeviceMIDIEvent(u,v?144:128,pitch,v,next-i));
   next=read(ms,pitch,v);
  }
  time.mSampleTime=i;AudioUnitRenderActionFlags flags=0;
  check(AudioUnitRender(u,&flags,&time,0,n,(AudioBufferList*)&b));
  fwrite(l,sizeof(float),n,stdout);
 }
 AudioUnitUninitialize(u);AudioComponentInstanceDispose(u);
}
