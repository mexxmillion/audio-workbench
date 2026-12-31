#pragma once
#include <cmath>
namespace flow {
// Live sends BPM on plugsync~ outlet 6. Some Max hosts supply the documented
// samples per beat instead. Both forms are distinct at Live audio rates.
inline double maxTempo(double raw, double sr, double previous){
 if(!std::isfinite(raw)||raw<=0)return previous;
 double bpm=raw<1000?raw:60*sr/raw;
 return bpm>=10&&bpm<=999?bpm:previous;
}
}
