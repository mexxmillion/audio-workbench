#include "Engine.h"
#include <cassert>
#include <cstdio>
using namespace ember;
int main() {
    Engine e;
    float o[2];
    int count = 0;
    for (int rate : {44100, 96000}) {
        e.prepare(rate);
        for (int b = 0; b < 5; b++)
            for (int m = 0; m < 7; m++)
                for (int h = 0; h < 5; h++)
                    for (int f = 0; f < 6; f++) {
                        auto p = preset(0);
                        p[Bypass] = 1;
                        p[DigitalBank] = b == 4;
                        p[Bank] = b % 4;
                        p[Mixer] = m % 4;
                        p[BusModel] = m < 4 ? 0 : m - 3;
                        p[HPMode] = h;
                        p[HPRev] = f % 2;
                        p[Model] = f;
                        p[DigA] = m % 5;
                        p[DigB] = h;
                        p[HPPeak] = .65f;
                        e.target = p;
                        e.panic();
                        e.syncPatch();
                        e.update();
                        e.note(52, .8f);
                        float peak = 0;
                        for (int i = 0; i < 1800; i++) {
                            e.render(o);
                            for (float x : o) {
                                assert(std::isfinite(x));
                                peak = std::max(peak, std::abs(x));
                            }
                        }
                        assert(peak > 1e-7);
                        count++;
                    }
    }
    fprintf(stderr, "%d bank, mixer, HPF and filter combinations passed\n", count);
    for (int mode = 0; mode <= 4; mode++) {
        DigitalOsc d;
        double diff = 0;
        for (int i = 0; i < 1500; i++) {
            float x = wrap(i * .01f);
            diff += std::abs(d.tick(mode, x, .01f, .15f) - d.tick(mode, x, .01f, .82f));
        }
        assert(diff > 1);
    }
    auto response = [](float hz) {
        HighPassStage h;
        double energy = 0;
        for (int i = 0; i < 48000; i++) {
            float v = h.tick(std::sin(tau * i * hz / 96000), std::tan(tau * .5f * 500 / 96000), 1.4142f, 0);
            if (i > 12000)
                energy += v * v;
        }
        return energy;
    };
    assert(response(50) < response(5000) * .001);
    e.prepare(48000);
    for (int k : {0, 1})
        for (int n = 0; n < 16; n++) {
            auto p = preset(9);
            p[OnEcho + k] = 1;
            p[Bypass] = 0;
            for (int j = 0; j < 32; j++) {
                int id = k ? MoonHallIIIds[j] : TideEchoIIIds[j];
                p[id] = spaceValue(id, k ? MoonHallIIBank[n][j] : TideEchoIIBank[n][j]);
                assert(p[id] >= specs[id].lo && p[id] <= specs[id].hi);
            }
            e.fx.clearSpace();
            e.fx.configureSpace(p, k);
            double energy = 0;
            for (int i = 0; i < 110000; i++) {
                o[0] = o[1] = i < 5000 ? .4f * std::sin(tau * i * 220 / 48000) : 0;
                e.fx.space(o, p, 120, k);
                for (float v : o) {
                    assert(std::isfinite(v));
                    if (i > 5000)
                        energy += v * v;
                }
            }
            if (energy < .000001)
                fprintf(stderr, "Silent tail %d %d\n", k, n);
            assert(energy > .000001);
        }
    fprintf(stderr, "32 Soundings II programs passed\n");
    for (int n = 13; n < 16; n++) {
        e.target = preset(n);
        e.prepare(48000);
        e.update();
        for (int note : {48, 55, 64})
            e.note(note, .9f);
        float peak = 0;
        for (int i = 0; i < 144000; i++) {
            if (i == 45000)
                for (int note : {48, 55, 64})
                    e.note(note, 0);
            e.render(o);
            for (float v : o) {
                assert(std::isfinite(v));
                peak = std::max(peak, std::abs(v));
            }
            fwrite(o, sizeof(o), 1, stdout);
        }
        assert(peak > .02f);
        fprintf(stderr, "%s peak %.3f\n", names[n], peak);
    }
}
