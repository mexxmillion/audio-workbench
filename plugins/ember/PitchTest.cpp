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
            p[PitchRoute] = 5;
            p[MixPitch] = -2;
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
        e.target[PitchRoute] = 5;
        e.target[MixPitch] = 7;
        e.prepare(48000);
        e.note(60, 1);
        float out[2];
        for (int i = 0; i < 5200; ++i)
            e.render(out);
        e.note(64, 1);
        assert(e.voices[0].aux.tick(e.p, e.sr) == retrigger);
    }
    for (int curve : {-1, 0, 1}) {
        Patch p = preset(9);
        p[MixPitch] = 8;
        p[PitchAttack] = 10;
        p[PitchCurve] = curve;
        AuxEnvelope env;
        env.trigger();
        for (int n = 0; n <= 5280; ++n) {
            float val = p[MixPitch] * env.tick(p, 48000);
            if (n == 0 || n == 5280)
                assert(val == 0);
            if (n == 480)
                assert(val == 8);
            if (n == 2880)
                assert(val == 4 - curve * 3);
        }
    }

    Patch p = preset(9);
    p[AuxSustain] = .5f;
    p[AuxRelease] = 50;
    AuxEnvelope env;
    env.trigger();
    for (int i = 0; i < 6000; ++i)
        env.tick(p, 48000);
    assert(env.level == .5f);
    env.release(p);
    for (int i = 0; i < 1200; ++i)
        env.tick(p, 48000);
    assert(env.tick(p, 48000) == .25f);
    for (int i = 0; i < 1200; ++i)
        env.tick(p, 48000);
    assert(env.level == 0);
    env.trigger();
    env.tick(p, 48000);
    env.release(p);
    assert(env.tick(p, 48000) == 1);
    p[Clock3] = 2;
    assert(thirdRate(p, 120) == 4);

    // The same two sources should work through direct, matrix and strip routing.
    for (int source : {5, 6}) {
        for (int path : {0, 1, 2, 3}) {
            Engine e;
            auto &q = e.target;
            q = preset(9);
            q[Wave3] = 3;
            q[OnDirect] = q[OnMatrix] = 1;
            q[PitchCRoute] = source;
            if (path == 1)
                q[source == 5 ? AuxDirect : ThirdDirect] = 12;
            if (path == 2) {
                q[Matrix] = source == 5 ? 12 : 13;
                q[Matrix + 1] = 1;
                q[Matrix + 2] = 1;
            }
            if (path == 3) {
                q[PitchRoute] = source;
                q[MixPitch] = 12;
            }
            e.prepare(48000);
            e.note(69, 1);
            float out[2], phase = e.voices[0].pa;
            e.render(out);
            float hz = wrap(e.voices[0].pa - phase) * 48000;
            assert(std::abs(hz - (path ? 880.f : 440.f)) < .25f);
        }
    }
}
