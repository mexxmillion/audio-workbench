#include "Engine.h"
#include <cassert>
#include <cstdio>
using namespace ember;
int main() {
    for (int sr : {32000, 44100, 48000, 96000}) {
        for (int m = 0; m < 5; ++m) {
            Patch p = preset(9);
            p[ChorusModel] = m;
            p[OnChorus] = p[Chorus] = 1;
            p[Speed] = 1;
            p[Depth] = .75;
            ChorusBank c;
            c.init(sr);
            c.configure(p, sr);
            double width = 0, change = 0;
            for (int n = 0; n < sr * 2; ++n) {
                float x = .3f * std::sin(tau * 220 * n / sr);
                c.advance(p, sr, 120);
                float l = c.process(0, x, x, p), r = c.process(1, x, x, p);
                assert(std::isfinite(l) && std::isfinite(r));
                width += std::abs(l - r);
                change += std::abs(l - x);
            }
            assert((width > 1) == (m == 1 || m == 2));
            assert((change > 1) == (m > 0));
            p[OnChorus] = 0;
            assert(c.process(0, .2f, .2f, p) == .2f);
            p[OnChorus] = 1;
            for (int n = 0; n < sr; ++n) {
                p[ChorusModel] = (n / 117) % 5;
                c.advance(p, sr, 120);
                float total = 0;
                for (float w : c.weights)
                    total += w;
                assert(std::abs(total - 1) < .001);
                assert(std::abs(c.process(0, .1f, .1f, p)) < 1);
            }
        }
        printf("%d Hz: chorus width, bypass and transitions passed\n", sr);
    }
}
