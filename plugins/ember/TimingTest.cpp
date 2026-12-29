#include "Engine.h"
#include <cassert>
#include <cstdio>
using namespace ember;

int main() {
    for (int sr : {32000, 44100, 48000, 96000}) {
        for (int bpm : {60, 120, 180}) {
            Engine e;
            auto &p = e.target;
            p = preset(9);
            e.host = bpm;
            p[Sync] = 1;
            p[OnL1] = p[OnL2] = 1;
            p[LReset1] = p[LReset2] = 2;
            p[Clock1] = p[Clock2] = p[Clock3] = 3;
            p[Type1] = p[Type2] = 3;
            p[Wave3] = 5;
            p[ChorusSync] = p[PhaserSync] = p[WowSync] = 3;
            p[DSync] = p[EchoSync] = p[PreSync] = 2;
            p[TideModSync] = p[MoonModSync] = 3;
            p[Bypass] = 0;
            p[OnEcho] = p[OnVerb] = p[EchoEngine] = p[VerbEngine] = 1;
            e.prepare(sr);
            e.note(57, .9f);
            int frames = sr * 15 / bpm;
            for (int n = 0; n < frames; ++n) {
                float out[2];
                e.render(out);
                for (auto y : e.voices[0].monitor)
                    assert(std::isfinite(y) && std::abs(y) <= 1.001);
                assert(std::isfinite(out[0]) && std::isfinite(out[1]));
            }
            auto &v = e.voices[0];
            for (float phase :
                 {v.lfo[0], v.lfo[1], v.phase3, e.fx.cp, e.fx.pp, e.fx.wp, float(e.fx.circuits.phase[3]),
                  float(e.fx.moon.phase / tau), float(e.fx.tide.phase / tau)})
                assert(std::abs(phase - .25f) < .001);
            for (float seconds : {e.fx.dt, e.fx.et, e.fx.preTime})
                assert(std::abs(seconds - 30.f / bpm) < .001);
        }
    }
    Chaos a, b, c;
    float last = 0, lastSmooth = 0, variation = 0, smoothed = 0, difference = 0;
    for (int n = 0; n < 48000; ++n) {
        float t = float(n % 1000) * .001f;
        float x = a.tick(n / 1000, t, 0, 1, 0, .001f);
        float y = b.tick(n / 1000, t, 0, 1, 1, .001f);
        float z = c.tick(n / 1000, t, 0, 0, 0, .001f);
        if (n) {
            assert(std::abs(x - last) < .02f);
            variation += std::abs(x - last);
            smoothed += std::abs(y - lastSmooth);
            difference += std::abs(x - z);
        }
        last = x;
        lastSmooth = y;
    }
    assert(variation > 5 && smoothed < variation * .6f && difference > 500);
    puts("Three LFOs, effects clocks, chaos continuity, detail and smoothing passed.");
}
