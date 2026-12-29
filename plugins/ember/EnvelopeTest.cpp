#include "Engine.h"
#include <cassert>
#include <cstdio>
using namespace ember;
int main() {
    for (int stage : {1, 2, 0})
        for (int style = 0; style < 3; style++) {
            assert(Envelope::curve(stage, style, 0) == (stage != 1));
            assert(Envelope::curve(stage, style, 1) == (stage == 1));
        }
    for (int sr : {44100, 48000, 96000, 192000})
        for (int style = 0; style < 3; style++) {
            Engine e;
            e.target = preset(9);
            e.target[StyleA] = e.target[StyleF] = style;
            for (int k = 0; k < 8; k++)
                e.target[A + k] = k % 4 == 2 ? .5f : .2f;
            e.prepare(sr);
            e.update();
            e.note(60, 1);
            float pair[2];
            auto &v = e.voices[0];
            int t = 0;
            while (v.amp.stage == 1 && t < sr) {
                e.render(pair);
                t++;
            }
            assert(std::abs(t - sr / 5) <= 1 && v.amp.y == 1 && v.filter.y == 1);
            for (int i = 0; i < sr / 5; i++)
                e.render(pair);
            assert(v.amp.y == .5f && v.filter.y == .5f);
            e.note(60, 0);
            int rel = 0;
            while (v.amp.y && rel < sr) {
                e.render(pair);
                rel++;
            }
            assert(std::abs(rel - sr / 5) <= 1 && v.filter.y == 0);
            printf("%d model %d peak %d sustain 0.5 zero %d\n", sr, style, t, rel);
            for (float duration : {.001f, .005f, .008f, .012f, .1234f, 1.75f, 10.f, 15.f}) {
                float c[] = {1 / (duration * sr), 1 / (duration * sr), .33f, 1 / (duration * sr)};
                Envelope a;
                a.trigger();
                for (int k : {1, 2, 0}) {
                    int n = 0;
                    while (n < 16 * sr) {
                        float y = a.calibrated(c, style, 1);
                        assert(y >= 0 && y <= 1);
                        n++;
                        if ((k == 1 && a.stage == 2) || (k == 2 && a.phase == 1) || (k == 0 && !a.y))
                            break;
                    }
                    assert(std::abs(n - duration * sr) <= 1.01f);
                    if (k == 2)
                        a.stage = 0;
                }
            }
        }
    for (int link : {1, 2}) {
        Engine e;
        e.target = preset(9);
        e.target[DReleaseA] = link;
        e.target[D] = .1f;
        e.prepare(48000);
        e.update();
        e.note(60, 1);
        float pair[2];
        for (int i = 0; i < 50; i++)
            e.render(pair);
        auto &a = e.voices[0].amp;
        float peak = a.y;
        e.note(60, 0);
        int n = 0;
        while (a.y && n < 48000) {
            e.render(pair);
            assert(a.y <= peak);
            n++;
        }
        assert(n == (link == 1 ? 4800 : 576));
    }
    Engine e;
    e.target = preset(12);
    e.prepare(48000);
    e.update();
    e.note(60, 1);
    float o[2], maximum = 0;
    int peak = 0;
    for (int n = 1; n <= 48000; n++) {
        e.render(o);
        if (e.voices[0].lagEnv > maximum) {
            maximum = e.voices[0].lagEnv;
            peak = n;
        }
    }
    printf("Solar Brass lag peak %.2f ms\n", peak / 48.);
}
