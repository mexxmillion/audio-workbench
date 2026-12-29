#include "Engine.h"
#include <cassert>
#include <cstdio>
using namespace ember;

int main() {
    for (int sr : {44100, 48000, 96000}) {
        for (int bank = 0; bank < 5; ++bank) {
            Engine e;
            auto &p = e.target;
            p = preset(9);
            p[Bank] = bank % 4;
            p[DigitalBank] = bank == 4;
            p[PitchEnv] = -2;
            p[PitchDecay] = 100;
            // Different filter contours must not move the pitch.
            p[FA] = bank ? .5f : .001f;
            p[FS] = bank ? 1.f : 0.f;
            p[FilterVel] = p[FilterKey] = 1;
            e.prepare(sr);
            e.note(69, .6f);
            auto &v = e.voices[0];
            for (int n = 0; n <= sr / 5; ++n) {
                float audio[2], phase = v.pa;
                e.render(audio);
                float hz = wrap(v.pa - phase) * sr;
                float semis = -2.f * std::max(0.f, 1.f - n / (.1f * sr));
                assert(std::abs(hz - 440 * std::exp2(semis / 12)) < .25f);
                if (bank == 0 && n % (sr / 20) == 0)
                    printf("%d Hz, %d ms: %.3f Hz\n", sr, n * 1000 / sr, hz);
            }
        }
    }
    for (int retrigger : {0, 1}) {
        Engine e;
        e.target = preset(9);
        e.target[Mode] = 1;
        e.target[MonoTrigger] = retrigger;
        e.target[PitchEnv] = 7;
        e.prepare(48000);
        e.note(60, 1);
        float out[2];
        for (int i = 0; i < 5200; ++i)
            e.render(out);
        e.note(64, 1);
        assert(e.voices[0].pitchContour.tick(e.p, e.sr) == retrigger);
    }
    for (int curve : {-1, 0, 1}) {
        Patch p = preset(9);
        p[PitchEnv] = 8;
        p[PitchAttack] = 10;
        p[PitchCurve] = curve;
        PitchContour env;
        env.trigger();
        for (int n = 0; n <= 5280; ++n) {
            float val = p[PitchEnv] * env.tick(p, 48000);
            if (n == 0 || n == 5280)
                assert(val == 0);
            if (n == 480)
                assert(val == 8);
            if (n == 2880)
                assert(val == 4 - curve * 3);
        }
    }
}
