#include "Engine.h"
#include <cassert>
#include <cstdio>
using namespace ember;

int main() {
    for (float sr : {44100.f, 48000.f, 96000.f}) {
        auto coef = [&](float hz) { return 1 - std::exp(-float(tau) * hz / sr); };
        Patch p = preset(9);
        p[Dirt] = .62f;
        p[OnDirt] = 1;
        std::array<DirtStage, 8> paths{};
        float peakError = 0, tone = 0, differences[8][8]{};
        for (int n = 0; n < 8192; ++n) {
            float x = .18f * std::sin(tau * 233 * n / sr);
            tone += coef(p[Tone]) * (sat(x * (1 + 14 * p[Dirt])) - tone);
            float outputs[8];
            for (int m = 0; m < 8; ++m) {
                p[DirtModel] = m;
                outputs[m] = paths[m].tick(x, p, sr, 0, coef(p[Tone]), coef(12));
                assert(std::isfinite(outputs[m]) && std::abs(outputs[m]) < 2);
                for (int j = 0; j < m; ++j)
                    differences[m][j] += std::abs(outputs[m] - outputs[j]);
            }
            const float reference = x + p[OnDirt] * p[Dirt] * (.62f * tone - x);
            // Optimized builds may fuse the multiply-add in only one of the paths.
            peakError = std::max(peakError, std::abs(outputs[0] - reference));
            assert(peakError < 2e-7f);
        }
        for (int m = 0; m < 8; ++m)
            for (int j = 0; j < m; ++j)
                assert(differences[m][j] > 1);
        DirtStage silence, live;
        for (int n = 0; n < 40000; ++n) {
            p[DirtModel] = n / 5000;
            p[DirtBias] = std::sin(.04f * n);
            p[DirtShape] = n % 2;
            p[CrushBits] = 2;
            p[CrushHold] = 64;
            p[Dirt] = 1;
            p[DirtHP] = 900;
            p[OnDirt] = n % 3 != 0;
            p[DirtMix] = n % 2;
            auto run = [&](DirtStage &s, float x) {
                return s.tick(x, p, sr, coef(p[DirtHP]), coef(p[Tone]), coef(12));
            };
            assert(run(silence, 0) == 0);
            float x = std::sin(.13f * n), y = run(live, x);
            assert(std::isfinite(y) && std::abs(y) < 3);
            if (!p[OnDirt] || !p[DirtMix]) assert(y == x);
        }
        printf("%.0f Hz passed all modes, silence and bypass, Classic peak error %.3g\n", sr, peakError);
    }
}
