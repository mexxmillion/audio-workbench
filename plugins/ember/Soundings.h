#pragma once
// Stereo sample adapter for the audio-workbench Soundings II processors.
// Included inside namespace ember. Buffers are allocated only in init().
namespace soundings {
using std::abs;
using std::max;
using std::min;
constexpr int N = 32;
inline float dbGain(float x) {
    return std::pow(10.f, x * .05f);
}
struct DelayLineData {
    std::vector<float> b;
    int w = 0, valid = 0;
    void clear() {
        valid = 0;
        w = 0;
    }
    void init(int n) {
        b.assign(n + 8, 0);
        w = 0;
    }
    float read(float d) {
        d = std::clamp(d, 1.f, float(b.size() - 2));
        if (valid == 0 || d >= valid + 1.f)
            return 0;
        float p = w - d;
        if (p < 0)
            p += b.size();
        int k = int(p) % b.size();
        float a = d > valid ? 0.f : b[k];
        return a + (p - int(p)) * (b[(k + 1) % b.size()] - a);
    }
    void put(float x) {
        if (valid < int(b.size()))
            ++valid;
        b[w] = x;
        if (++w == b.size())
            w = 0;
    }
};

template <bool VERB> struct Processor {
    DelayLineData delay[2], tank[8], diff[8];
    float sr, phase, env, hp[2], lp[2], damp[8], a[N], timing;
    bool fresh;
    void init(double rate) {
        sr = rate;
        for (auto &l : delay)
            l.init(sr * (VERB ? 4.2 : 6.2));
        for (auto &l : tank)
            l.init(sr * .21);
        for (auto &l : diff)
            l.init(sr * .025);
        reset();
    }
    void reset() {
        rise = 1;
        phase = env = 0;
        hold = counter = 0;
        pulse = 0;
        for (auto &l : bass)
            l = {};
        for (auto &l : treble)
            l = {};
        for (auto &l : band)
            l = {};
        for (int i = 0; i < 2; i++)
            sw[i] = last[i] = sample[i] = 0;
        fresh = true;
        for (auto &v : hp)
            v = 0;
        for (auto &v : lp)
            v = 0;
        for (auto &v : damp)
            v = 0;
        for (auto group : {delay, tank, diff})
            for (int i = 0; i < (group == delay ? 2 : 8); i++)
                group[i].clear();
    }
    struct Pole {
        float z = 0;
        float run(float x, float a) {
            float v = (x - z) * a;
            z += 2 * v;
            return z - v;
        }
    };
    Pole bass[8], treble[8], band[2];
    float rise = 1;
    float gate = 0, pre = 0, sw[2] = {}, last[2] = {}, sample[2] = {};
    int hold = 0, counter = 0;
    double pulse = 0;
    static float coef(float hz, float sr) {
        float t = tanf(3.14159265f * min(.45f, hz / sr));
        return t / (1 + t);
    }

    inline static constexpr double beats[] = {0, .125, .25, 1. / 3, .5, .75, 1, 1.5, 2, 4, 8};
    void align(double ppq, int division) {
        if (division) {
            pulse = ppq / beats[division];
            pulse -= std::floor(pulse);
        }
    }
    float p[N]{};
    float threshold, attack, release, s, rel, low, high, lo, hi, shelf, bw, drive, ca, sa, swell;
    void configure(const float *params) {
        std::copy_n(params, N, p);
        int color = p[11];
        threshold = dbGain(p[24]);
        attack = 1 - expf(-4605 / (sr * p[26]));
        release = 1 - expf(-4605 / (sr * p[27]));
        s = 1 - expf(-70 / sr);
        rel = expf(-6 / sr);
        low = 1 - expf(-6.283185f * p[4] / sr);
        high = 1 - expf(-6.283185f * p[5] / sr);
        lo = coef(p[16], sr);
        hi = coef(p[18], sr);
        shelf = dbGain(p[19]);
        constexpr float cut[] = {VERB ? 8200.f : 7500.f, VERB ? 12800.f : 3500.f, 20000, 9300, 14300, 5100};
        bw = coef(cut[color], sr);
        constexpr float gain[] = {1.45f, 1.f, 0, 0, 2.45f, 1.9f};
        drive = gain[color] + p[VERB ? 22 : 6] * .038f;
        ca = cosf(p[20] * .007854f);
        sa = sinf(p[20] * .007854f);
        swell = p[23] > 0 ? 1 - expf(-4000 / (sr * p[23])) : 1;
    }
    void tick(float *data, double bpm, int modSync = 0) {
        int mode = p[10], color = p[11], gm = p[13];
        float time = p[1];

        auto ms = [&](int id, float fallback) {
            return p[id] ? float(60000 * beats[int(p[id])] / bpm) : fallback;
        };
        float pred = ms(12, p[3]);
        if (!VERB)
            time = ms(12, time);
        int holdSamples = int(.001 * sr * ms(14, p[25]));
        double period = .001 * sr * ms(15, p[30]);
        if (fresh) {
            std::copy(p, p + N, a);
            timing = time;
            pre = pred;
            fresh = false;
            gate = gm ? 0 : 1;
        }

        constexpr int ch = 2;
        for (int i = 0; i < N; i++)
            a[i] += s * (p[i] - a[i]);
        timing += s * (time - timing);
        pre += s * (pred - pre);
        float x[] = {data[0], data[1]}, y[2] = {};
        float input = max(abs(x[0]), abs(x[1]));
        if (input > .003f && input > env * 2.5f)
            rise = 0;
        env = max(env * rel, input);
        rise = min(1.f, rise + 1000.f / (sr * max(1.f, a[23])));
        phase += 6.283185f * cycleRate(modSync,a[21],float(bpm)) / sr;
        if (phase > 6.283185f)
            phase -= 6.283185f;
        auto filter = [&](float u, int c) {
            hp[c] += low * (u - hp[c]);
            lp[c] += high * (u - hp[c] - lp[c]);
            return lp[c];
        };
        auto model = [&](float u, int c) {
            if (color != 2)
                u = band[c].run(u, bw);
            if (color == 4) {
                float q = tanhf(u * drive + .24f);
                u = (q - tanhf(.24f)) / drive;
            } else if (drive > .001f)
                u = tanhf(u * drive) / drive;
            if (color == 3) {
                if (counter % 2 == 0)
                    sample[c] = truncf(u * 2048) / 2048;
                u = sample[c];
            }
            if (color == 5) {
                float z = u;
                u = .8f * u + .2f * last[c];
                last[c] = z;
            }
            return u;
        };
        auto soften = [&](float u, int j) {
            float l = treble[j].run(u, hi);
            return l + (u - l) * shelf;
        };
        auto spread = [&](float u, int c, int first, int count, float amount) {
            for (int j = first; j < first + count; j++) {
                auto &l = diff[4 * c + j];
                float g = .24f + .0052f * amount,
                      z = l.read(sr * .001f * (3.71f + 3.32f * j + c * .81f) * (VERB && mode == 2 ? .56f : 1.f));
                l.put(u + g * z);
                u = z - g * (u + g * z);
            }
            return u;
        };
        if constexpr (VERB) {
            for (int c = 0; c < 2; c++) {
                float u = filter(x[c], c);
                sw[c] += swell * (abs(u) - sw[c]);

                delay[c].put(model(u, c));
                float offset = 1 + sr * .001f * pre;
                float early = delay[c].read(offset + sr * (.0081f + c * .0037f)) -
                              .64f * delay[c].read(offset + sr * (.0191f + c * .0049f)) +
                              .45f * delay[c].read(offset + sr * (.0341f - c * .005f));
                y[c] = early * a[31] * .006f;
                u = delay[c].read(offset);
                float cloud = spread(u, c, 0, 4, a[6]);
                x[c] = u + (cloud - u) * min(1.f, a[6] * .022f);
            }
            float t[8], sum = 0;
            constexpr float lengths[] = {29.7, 34.9, 39.3, 43.7, 51.1, 57.7, 63.1, 71.9};
            float scale = (.36f + .012f * a[2]) * (mode == 1 ? .57f : mode == 2 ? .39f : mode == 3 ? 1.64f : 1.f);
            for (int j = 0; j < 8; j++) {
                float len = lengths[j] * scale * .001f;
                float z =
                    tank[j].read(sr * (len + .000012f * (a[7] + (color == 5 ? 15 : 0)) * sinf(phase + j * 2.39f)));
                float u = soften(z, j), l = bass[j].run(u, lo), k = -6.90776f * len / a[1];
                t[j] = l * expf(k / a[17]) + (u - l) * expf(k);
                sum += t[j];
                y[j % 2] += (j & 2 ? -1 : 1) * z * .38f;
            }
            for (int j = 0; j < 8; j += 2) {
                float u = t[j] - .25f * sum, v = t[j + 1] - .25f * sum;
                float sign = j & 2 ? -1 : 1;
                t[j] = ca * u - sa * v * sign;
                t[j + 1] = ca * v + sa * u * sign;
            }
            for (int j = 0; j < 8; j++)
                tank[j].put((j & 4 ? -.55f : .55f) * x[j % 2] + t[(j + 3) % 8]);
        } else {
            float fb = min(.965f, a[2] * .01f);
            for (int c = 0; c < 2; c++) {
                float d = sr * .001f *
                          (timing * (1 + a[3] * .01f) * (c ? a[31] * .01f : 1.f) +
                           .025f * (a[7] + (color == 5 ? 18 : 0)) * sinf(phase + c * 1.7f) +
                           a[23] * .004f * sinf(phase * 11 + c));
                float z = delay[c].read(d);
                if (mode == 3)
                    z = .55f * z + .27f * delay[c].read(d * .5f) + .18f * delay[c].read(d * (c ? .75f : .3333f));
                z = filter(z, c);
                y[c] = z + (spread(z, c, 0, 2, a[22]) - z) * a[22] * .01f;
            }
            for (int c = 0; c < 2; c++) {
                float z = soften(y[mode == 1 ? 1 - c : c], c);
                z -= bass[c].run(z, lo) * a[17] * .01f;
                z += (spread(z, c, 2, 2, a[20]) - z) * a[20] * .01f;
                if (mode == 2)
                    z = .78f * z + .22f * y[1 - c];
                float u = (mode == 1 ? (c ? 0 : .5f * (x[0] + x[1])) : x[c]) + fb * z;
                delay[c].put(model(u, c));
            }
        }
        counter ^= 1;
        bool open = gm == 0;
        if (gm == 1 || gm == 2) {
            float detector = gm == 1 ? input : max(abs(y[0]), abs(y[1]));
            if (detector >= threshold)
                hold = holdSamples;
            open = hold > 0;
            if (hold > 0)
                --hold;
        }
        if (gm == 3) {
            double position = pulse - a[29] * .01;
            position -= floor(position);
            open = position * period < holdSamples;
        }
        pulse += 1 / period;
        if (pulse >= 1)
            pulse -= 1;
        gate += (open ? attack : release) * ((open ? 1.f : 0.f) - gate);
        float mid = .5f * (y[0] + y[1]), mix = a[0] * .01f;
        for (int c = 0; c < ch; c++) {
            float wet = mid + (ch == 1 ? 0 : (y[c] - mid) * a[8] * .01f);
            float out = (1 - mix) * data[c] + mix * wet * (VERB && a[23] > 0 ? rise : 1.f) *
                                                  (1 - (1 - gate) * a[28] * .01f) / (1 + env * .14f * a[9]);
            data[c] = out;
        }
    }
};
} // namespace soundings
