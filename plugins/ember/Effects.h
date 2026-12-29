#pragma once
// Included inside namespace ember. Configure after each smoothed patch update.
struct Line {
    std::vector<float> data;
    int i = 0;
    void init(int n) {
        data.assign(n + 3, 0);
        i = 0;
    }
    float read(float n) {
        float pos = i - clamp(n, 1.f, float(data.size() - 2));
        if (pos < 0)
            pos += data.size();
        int j = int(pos);
        if (j >= int(data.size()))
            return data[0];
        return data[j] + (pos - j) * (data[j + 1 == data.size() ? 0 : j + 1] - data[j]);
    }
    void push(float x) {
        data[i] = x;
        if (++i == int(data.size()))
            i = 0;
    }
};
#include "Soundings.h"
#include "Dirt.h"
// Short, band-limited BBD-style taps. Each circuit keeps its own running clock.
// Blend returns during changes so even rapid key presses never jump a read head.
struct ChorusBank {
    struct Channel {
        Line bbd;
        float dc = 0, pre = 0, anti = 0, post = 0, tone = 0, pedal = 0;
    } ch[2];
    double phase[4]{};
    float ms = 0, highpass = 0, lowpass = 0, jTone = 0, ceTone = 0;
    float weights[5]{}, fade = 0, delta[5]{};
    int selected = -1, remaining = 0;

    void init(float sr) {
        *this = ChorusBank{};
        ms = sr * .001f;
        fade = std::ceil(.018f * sr);
        auto pole = [sr](float hz) { return 1 - std::exp(-float(tau) * hz / sr); };
        highpass = pole(62);
        lowpass = pole(10500);
        ceTone = pole(3700);
        for (auto &c : ch) c.bbd.init(int(sr * .016f));
    }
    void configure(const Patch &p, float sr) {
        jTone = 1 - std::exp(-float(tau) * (2200 + 7000 * p[ChorusTone]) / sr);
    }
    void advance(const Patch &p, float sr, float bpm) {
        int model = int(p[ChorusModel]);
        if (selected != model) {
            if (selected < 0) weights[model] = 1;
            else {
                remaining = int(fade);
                for (int k = 0; k < 5; ++k)
                    delta[k] = (float(k == model) - weights[k]) / fade;
            }
            selected = model;
        }
        if (remaining) {
            --remaining;
            for (int k = 0; k < 5; ++k)
                weights[k] = remaining ? weights[k] + delta[k] : float(k == model);
        }
        const double speeds[] = {.513, .863, 9.75, p[Speed]};
        for (int j = 0; j < 4; ++j) {
            phase[j] += p[ChorusSync] ? double(cycleRate(int(p[ChorusSync]),0,bpm))/sr : speeds[j]/sr;
            if (phase[j] >= 1) phase[j] -= 1;
        }
    }
    float triangle(int j) const { return 1 - 4 * std::abs(float(phase[j]) - .5f); }
    float process(int side, float x, float original, const Patch &p) {
        auto &c = ch[side];
        c.dc += highpass * (x - c.dc);
        c.pre += lowpass * (x - c.dc - c.pre);
        c.anti += lowpass * (c.pre - c.anti);
        c.bbd.push(sat(1.25f * c.anti) * .8f);
        if (!remaining && !selected) {
            c.post = c.tone = c.pedal = 0;
            return original;
        }
        // Read after push. Add one sample for the write cursor.
        auto tap = [&](float delayMs) { return c.bbd.read(1 + ms * delayMs); };
        float jWet = 0;
        for (int k = 0; k < 2; ++k)
            if (weights[k+1] > 0)
                jWet += weights[k+1] * tap(3.505f + (side ? -1.845f : 1.845f) * triangle(k));
        if (weights[3] > 0)
            jWet += weights[3] * tap(3.5f + .2f * triangle(2));
        c.post += lowpass * (jWet - c.post);
        c.tone += jTone * (c.post - c.tone);
        // Common CE sweep keeps a mono source centered. Rate and depth remain independent.
        float delay = 6.5f + 2.6f * p[Depth] * triangle(3);
        c.pedal += ceTone * (tap(delay) - c.pedal);
        float amount = p[OnChorus] * p[Chorus];
        float wet = c.tone + weights[4] * c.pedal;
        return x + weights[0] * (original - x) + amount * (.72f * wet - .38f * (1 - weights[0]) * x);
    }
};

struct Effects {
    ChorusBank circuits;
    soundings::Processor<false> tide;
    soundings::Processor<true> moon;
    bool active[2]{};
    void hostPosition(double ppq, const Patch &p) {
        tide.align(ppq, int(p[TideEchoIIIds[15]]));
        moon.align(ppq, int(p[MoonHallIIIds[15]]));
    }
    void clearSpace() {
        tide.reset();
        moon.reset();
        active[0] = active[1] = false;
    }
    void configureSpace(const Patch &p, int kind) {
        float params[soundings::N];
        for (int i = 0; i < soundings::N; ++i) {
            int id = kind ? MoonHallIIIds[i] : TideEchoIIIds[i];
            params[i] = spaceNative(id, p[id]);
        }
        if (kind)
            moon.configure(params);
        else
            tide.configure(params);
    }
    void space(float *out, const Patch &p, float bpm, int kind) {
        float amount = p[OnEcho + kind] * (1 - p[Bypass]);
        if (amount <= 0 || !p[EchoEngine + kind]) {
            if (active[kind]) {
                if (kind)
                    moon.reset();
                else
                    tide.reset();
                active[kind] = false;
            }
            return;
        }
        active[kind] = true;
        float pair[] = {out[0], out[1]};
        if (kind)
            moon.tick(pair, bpm, int(p[MoonModSync]));
        else
            tide.tick(pair, bpm, int(p[TideModSync]));
        for (int i = 0; i < 2; i++)
            out[i] += amount * (pair[i] - out[i]);
    }

    struct Channel {
        Line chorus, delay, echo, pre, comb[6], ap[3];
        float lp = 0, hp = 0, bass = 0, mid = 0, ph[6]{}, fb = 0, tape = 0, damper[6]{};
        DirtStage distortion;
    } ch[2];
    float preTime = -1;
    float sr = 44100, level = 0, cp = 0, pp = 0, wp = 0, dt = 0, et = 0;
    void init(float fs) {
        preTime = -1;
        circuits.init(fs);
        tide.init(fs);
        moon.init(fs);
        active[0] = active[1] = false;
        sr = fs;
        level = cp = pp = wp = dt = et = 0;
        for (auto &c : ch) {
            c = Channel{};
            c.chorus.init(sr * .05);
            c.delay.init(sr * 3.1);
            c.echo.init(sr * 3.1);
            c.pre.init(sr * 3.1);
            for (auto &l : c.comb)
                l.init(sr * .052);
            for (auto &l : c.ap)
                l.init(sr * .015);
        }
    }
    // Fixed for the control interval. Switch ramps and detector levels remain audio-rate.
    float dirtHP, tone, dc, bass, mid, attack, release, tapeLP, masterHP, masterLP;
    float lowGain, midGain, highGain;
    static float db(float d) { return std::exp2(d / 6.0206f); }
    void configure(const Patch &p) {
        auto coef = [&](float hz) { return 1 - std::exp(-float(tau) * hz / sr); };
        circuits.configure(p, sr);
        dirtHP = coef(p[DirtHP]);
        tone = coef(p[Tone]);
        dc = coef(12);
        bass = coef(190);
        mid = coef(2900);
        attack = coef(29);
        release = coef(1.35);
        tapeLP = coef(3400);
        masterHP = coef(p[HP]);
        masterLP = coef(p[LP]);
        lowGain = db(p[Low]);
        midGain = db(p[Mid]);
        highGain = db(p[High]);
        for (int kind = 0; kind < 2; ++kind)
            if (p[EchoEngine + kind])
                configureSpace(p, kind);
    }
    void tick(float *out, const Patch &p, float bpm) {
        circuits.advance(p, sr, bpm);
        cp = wrap(cp + cycleRate(int(p[ChorusSync]),p[Speed],bpm) / sr);
        pp = wrap(pp + cycleRate(int(p[PhaserSync]),p[Spin],bpm) / sr);
        wp = wrap(wp + cycleRate(int(p[WowSync]),p[WowRate],bpm) / sr);
        float d = beatTime(int(p[DSync]),p[Time],bpm);
        float age = beatTime(int(p[EchoSync]),p[Age],bpm);
        float preDelay = beatTime(int(p[PreSync]),p[Pre],bpm);
        // Slew changes to a synced pre-delay; preserve the old free-time smoothing.
        if (preTime < 0 || (!p[PreSync] && std::abs(preTime - preDelay) < .001f))
            preTime = preDelay;
        else
            preTime += (preDelay - preTime) * std::min(1.f,80.f/sr);
        dt = dt ? dt + .0006f * (d - dt) : d;
        et = et ? et + .0003f * (age - et) : age;
        float taps[] = {ch[0].delay.read(dt * sr), ch[1].delay.read(dt * sr)};
        float dry[] = {out[0], out[1]};
        for (int i = 0; i < 2; i++) {
            auto &c = ch[i];
            float &x = out[i];
            x = c.distortion.tick(x, p, sr, dirtHP, tone, dc);
            c.bass += bass * (x - c.bass);
            c.mid += mid * (x - c.mid);
            x += p[OnEQ] * (c.bass * lowGain + (c.mid - c.bass) * midGain + (x - c.mid) * highGain - x);
        }
        float peak = std::max(std::abs(out[0]), std::abs(out[1]));
        level += (peak - level) * (peak > level ? attack : release);
        float gain =
            db(p[Make] - std::max(0.f, 6.0206f * std::log2(level + .000001f) - p[Thresh]) * (1 - 1 / p[Comp]));
        for (int i = 0; i < 2; i++) {
            auto &c = ch[i];
            float &x = out[i];
            x *= 1 + p[OnComp] * (gain - 1);
            float mod = std::sin(float(tau) * (cp + i * .38f));
            c.chorus.push(x);
            float original = x + p[OnChorus] * p[Chorus] * .7f *
                                   (c.chorus.read(sr * (.013f + .004f * p[Depth] * mod)) - .65f * x);
            x = circuits.process(i, x, original, p);
            float f = p[Center] * std::exp2(2.5f * p[Motion] * std::sin(float(tau) * (pp + i * .14f)));
            float h = std::tan(float(tau / 2) * std::min(.42f, f / sr)), a = (h - 1) / (h + 1);
            float v = x + c.fb * p[Feed];
            for (auto &z : c.ph) {
                float y = a * v + z;
                z = v - a * y;
                v = y;
            }
            c.fb = sat(v);
            x += p[OnPhase] * .5f * p[Phase] * (v - x);
            c.delay.push(p[OnDelay] * (1 - p[Bypass]) * x * (i ? .54f : 1.f) + taps[1 - i] * p[Back]);
            x += p[OnDelay] * taps[i] * p[Delay];
        }
        space(out, p, bpm, 0);
        if (!p[EchoEngine])
            for (int i = 0; i < 2; i++) {
                auto &c = ch[i];
                float &x = out[i];
                float wobble = std::sin(float(tau) * wp) + .17f * std::sin(float(tau * 11) * wp);
                float tape = c.echo.read(sr * (et + .0024f * p[Wow] * wobble));
                c.tape += tapeLP * (tape - c.tape);
                c.echo.push(sat(p[OnEcho] * (1 - p[Bypass]) * x + c.tape * p[Regen]));
                x += p[OnEcho] * p[Echo] * c.tape;
            }
        space(out, p, bpm, 1);
        if (!p[VerbEngine])
            for (int i = 0; i < 2; i++) {
                auto &c = ch[i];
                float &x = out[i];
                c.pre.push(p[OnVerb] * (1 - p[Bypass]) * x);
                float feed = c.pre.read(1 + preTime * sr), wet = 0;
                constexpr float lengths[] = {.0297, .0331, .0353, .0371, .0411, .0437};
                for (int j = 0; j < 6; j++) {
                    auto &l = c.comb[j];
                    float y = l.read(std::round(sr * (lengths[j] + .00053f * i)));
                    c.damper[j] += (1 - .94f * p[Damp]) * (y - c.damper[j]);
                    l.push(feed + (.59f + .377f * p[Size]) * c.damper[j]);
                    wet += y * .135f;
                }
                float times[] = {.0051, .0037, .0017};
                for (int j = 0; j < 3; j++) {
                    auto &l = c.ap[j];
                    float y = l.read(std::round(sr * (times[j] + .00031f * i)));
                    l.push(wet + .55f * y);
                    wet = y - .55f * (wet + .55f * y);
                }
                x += p[OnVerb] * p[Verb] * (wet - .33f * x);
            }
        for (int i = 0; i < 2; i++) {
            auto &c = ch[i];
            float &x = out[i];
            c.hp += masterHP * (x - c.hp);
            c.lp += masterLP * (x - c.hp - c.lp);
            x += p[OnMaster] * (c.lp - x);
        }
        float m = .5f * (out[0] + out[1]);
        for (int i = 0; i < 2; i++)
            out[i] = p[Bypass] * dry[i] + (1 - p[Bypass]) * (out[i] + (out[i] - m) * (p[Wide] - 1) * p[OnMaster]);
    }
};
