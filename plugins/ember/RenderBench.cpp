#include "Engine.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
using namespace ember;

// With a file argument, emit interleaved float32 stereo for regression comparisons.
int main(int argc, char **argv) {
    using Clock = std::chrono::steady_clock;
    FILE *file = argc > 1 ? std::fopen(argv[1], "wb") : nullptr;
    if (argc > 1 && !file)
        return 1;
    constexpr int frames = 48000;
    std::vector<float> audio(2 * frames);
    for (int test = -4; test < (file ? presetCount : 0); ++test) {
        Engine e;
        auto &p = e.target;
        p = preset(test < 0 ? 9 : test);
        int notes = test == -4 ? 0 : test == -3 ? 1 : 12;
        if (test == -1) {
            p[Bypass] = 0;
            p[EchoEngine] = p[VerbEngine] = p[OnEcho] = p[OnVerb] = p[OnDirt] = 1;
            p[DirtModel] = 4;
            p[VelocityMap + 6] = .4f;
            p[KeyMap + 7] = -.2f;
        }
        e.prepare(48000);
        e.update();
        for (int j = 0; j < notes; j++)
            e.note(43 + j, .6f + .03f * j);
        auto start = Clock::now();
        for (int n = 0; n < frames; ++n) {
            if (file && test >= 0 && n % 3000 == 0) {
                e.host = 95 + n / 3000;
                e.wheel = n / float(frames);
                p[Cut] = 160 + n * .22f;
                p[DirtModel] = (n / 3000) % 8;
                p[OnDirt] = p[OnVerb] = p[OnEcho] = 1;
                p[Bypass] = n == 12000;
                p[VerbEngine] = p[EchoEngine] = n >= 18000;
                if (n == 9000)
                    e.note(69, .71f);
                if (n == 33000)
                    for (int k = 0; k < 128; k++)
                        e.note(k, 0);
            }
            e.render(audio.data() + 2 * n);
        }
        auto elapsed = std::chrono::duration<double, std::nano>(Clock::now() - start).count();
        for (float x : audio)
            if (!std::isfinite(x))
                return 2;
        if (file && std::fwrite(audio.data(), sizeof(float), audio.size(), file) != audio.size())
            return 3;
        std::printf("%s %.1f ns/frame\n",
                    test < 0 ? (test == -4   ? "Idle"
                                : test == -3 ? "Single"
                                : test == -2 ? "Poly"
                                             : "Poly+FX")
                             : names[test],
                    elapsed / frames);
    }
    if (file && std::fclose(file))
        return 4;
}
