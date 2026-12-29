#pragma once

// Single audio writer, independent peak collectors for the two output channels.
struct OutputPeaks {
    std::atomic<float> peak[2]{};
    void push(int channel, float value) noexcept {
        auto &dest = peak[channel];
        if (value > dest.load(std::memory_order_relaxed))
            dest.store(value, std::memory_order_relaxed);
    }
    float read(int channel) noexcept { return peak[channel].exchange(0.f, std::memory_order_relaxed); }
};

static const Colour phosphor(0xffa2f9ca);
struct StereoDisplay : Component, private Timer {
    OutputPeaks &source;
    struct Channel {
        float level = -60, peak = -60;
        double until = 0;
    } channels[2];
    explicit StereoDisplay(OutputPeaks &s) : source(s) {
        setInterceptsMouseClicks(false, false);
        // Discard peaks collected while the editor was closed.
        source.read(0);
        source.read(1);
        startTimerHz(30);
    }
    double last = juce::Time::getMillisecondCounterHiRes();
    void timerCallback() override { sample(juce::Time::getMillisecondCounterHiRes()); }
    void sample(double now) {
        float dt = float(jmax(0., now - last) * .001);
        last = now;
        bool changed = false;
        for (int c = 0; c < 2; ++c) {
            auto &ch = channels[c];
            float db = Decibels::gainToDecibels(source.read(c), -60.f);
            auto prev = ch;
            ch.level = jmax(db, ch.level - 32 * dt);
            if (db >= ch.peak) {
                ch.peak = db;
                ch.until = now + 650;
            } else if (now >= ch.until)
                ch.peak = jmax(ch.level, ch.peak - 48 * dt);
            changed |= prev.level != ch.level || prev.peak != ch.peak;
        }
        if (changed)
            repaint();
    }
    void paint(Graphics &g) override {
        g.setFont(digits(9.8f));
        g.setColour(phosphor.withAlpha(.8f));
        constexpr int ticks[] = {-48, -36, -24, -18, -12, -6, 0};
        for (int db : ticks) {
            g.setColour(db == 0 ? Colour(0xffff9066) : phosphor.withAlpha(.82f));
            g.drawText(String(db), 7 + (db + 48) * 5, 0, 26, 13, Justification::centred);
        }
        for (int c = 0; c < 2; ++c) {
            int y = 16 + 13 * c;
            g.setColour(phosphor);
            g.setFont(digits(11.5f));
            g.drawText(c ? "R" : "L", 0, y - 3, 15, 14, Justification::centred);
            auto &ch = channels[c];
            for (int n = 0; n <= 48; ++n) {
                int x = 18 + 5 * n, db = n - 48;
                bool lit = ch.level >= db || int(std::floor(ch.peak)) == db;
                Colour light = db >= -3 ? Colour(0xffff8253) : phosphor;
                if (lit) {
                    g.setColour(light.withAlpha(.08f));
                    g.fillRect(x - 3, y - 3, 10, 14);
                    g.setColour(light.withAlpha(.19f));
                    g.fillRect(x - 1, y - 1, 6, 10);
                }
                g.setColour(light.withAlpha(lit ? 1.f : .105f));
                g.fillRect(x, y, 4, 8);
            }
        }
    }
};

// The idle trace is independent of the random stream used by sounding voices.
// One instance follows audio time, another follows UI time if a host sleeps the instrument.
struct FreeTrace {
    Chaos noise[3];
    float lag[2]{};
    static unsigned pack(float x, int j) {
        return unsigned(128 + roundToInt(127 * jlimit(-1.f, 1.f, x))) << (8 * j);
    }
    template <class Read> unsigned sample(Read get, double seconds, double cycle3, float host) {
        float bpm = get(Sync) && host > 0 ? jlimit(40.f, 400.f, host) : get(Tempo);
        unsigned frame = 0;
        for (int j = 0; j < 3; ++j) {
            bool third = j == 2;
            int reset = third ? int(get(Reset3)) : int(get(LReset1 + j));
            if (third ? reset != 0 : (!get(OnL1 + j) || reset >= 2 || (reset == 0 && get(Retrig))))
                continue;
            float hz = cycleRate(int(get(third ? Clock3 : Clock1 + j)), get(third ? Rate3 : L1 + 2 * j), bpm);
            double t = (third ? cycle3 : seconds * hz) + get(third ? Phase3 : LPhase1 + j);
            auto cycle = uint32_t(t);
            float x = float(t - cycle);
            int shape = int(get(third ? Wave3 : Shape1 + 2 * j)), type = third ? 0 : int(get(Type1 + j));
            float y = modulationWave(shape, x, Chaos::knot(cycle + 317u * (j + 1)));
            if (type == 3 || shape == 5)
                y = noise[j].tick(cycle, x, j, get(Detail1 + j), get(Smooth1 + j), hz / 180.f);
            if (type == 1) {
                float steps = get(LSteps1 + j);
                y = std::round(y * steps) / steps;
            }
            if (type == 2) {
                float k = 1 - std::exp(-1.f / (180 * get(LSlew1 + j)));
                lag[j] += k * (y - lag[j]);
                y = lag[j];
            }
            frame |= pack(y, j);
        }
        return frame;
    }
};

// Four signed values packed into one lock-free frame at 180 Hz.
struct LfoHistory {
    static constexpr unsigned capacity = 256, window = 90;
    std::atomic<unsigned> frames[capacity]{}, head{0};
    double clock = 0;
    FreeTrace idle;
    std::atomic<double> seconds{0}, cycle3{0};
    std::atomic<float> host{0};
    void capture(const Engine &e) noexcept {
        clock += 180;
        if (clock < e.sr)
            return;
        clock -= e.sr;
        const Voice *voice = nullptr;
        for (const auto &v : e.voices)
            if ((v.on || v.amp.y) && (!voice || (v.on != voice->on ? v.on : v.age > voice->age)))
                voice = &v;
        double now = double(e.clockSamples) / e.sr;
        double third = double(e.freeCycle3) + e.freePhase3;
        seconds.store(now, std::memory_order_relaxed);
        cycle3.store(third, std::memory_order_relaxed);
        host.store(e.host, std::memory_order_relaxed);
        unsigned frame = idle.sample([&](int id) { return e.p[id]; }, now, third, e.host);
        if (voice) {
            frame = 0;
            for (int j = 0; j < 4; ++j)
                if (j >= 2 || e.p[OnL1 + j] > 0)
                    frame |= FreeTrace::pack(voice->monitor[j], j);
        }
        unsigned n = head.load(std::memory_order_relaxed);
        frames[n % capacity].store(frame, std::memory_order_relaxed);
        head.store(n + 1, std::memory_order_release);
    }
};

// Shared by the strip and the large panel. Never write into the audio ring from a timer.
struct ScopeFeed {
    LfoHistory &history;
    std::atomic<float> **params;
    FreeTrace preview;
    unsigned last = 0, revision = 0;
    bool standby = false;
    double updated = 0, cycle3 = 0, seconds = 0;
    std::array<unsigned, LfoHistory::window> trace{};
    void update(double now) {
        auto n = history.head.load(std::memory_order_acquire);
        if (n != last) {
            last = n;
            standby = false;
            updated = now;
            cycle3 = history.cycle3.load(std::memory_order_relaxed);
            seconds = history.seconds.load(std::memory_order_relaxed);
            for (unsigned i = 0; i < trace.size(); ++i)
                trace[i] = history.frames[(n - LfoHistory::window + i) % LfoHistory::capacity].load(
                    std::memory_order_relaxed);
            ++revision;
            return;
        }
        // Allow ordinary block jitter. With no audio callbacks keep only free clocks moving.
        if (last && !standby && now - updated < 95)
            return;
        standby = true;
        if (!updated)
            updated = now - 500;
        const double interval = 1000. / 180;
        int count = int(std::min(double(trace.size()), (now - updated) / interval));
        if (count < 1)
            return;
        std::move(trace.begin() + count, trace.end(), trace.begin());
        auto read = [this](int i) { return params[i]->load(std::memory_order_relaxed); };
        float host = history.host.load(std::memory_order_relaxed);
        float bpm = read(Sync) && host > 0 ? jlimit(40.f, 400.f, host) : read(Tempo);
        double step = cycleRate(int(read(Clock3)), read(Rate3), bpm) / 180.;
        for (size_t i = trace.size() - count; i < trace.size(); ++i) {
            seconds += 1. / 180;
            cycle3 += step;
            trace[i] = preview.sample(read, seconds, cycle3, host);
        }
        updated = count == int(trace.size()) ? now : updated + count * interval;
        ++revision;
    }
};

struct LfoDisplay : Component, private Timer {
    ScopeFeed &feed;
    unsigned last = 0;
    std::array<unsigned, LfoHistory::window> trace{};
    int channel;
    LfoDisplay(ScopeFeed &source, int index = -1) : feed(source), channel(index) {
        setInterceptsMouseClicks(false, false);
        startTimerHz(30);
    }
    void timerCallback() override {
        if (!isVisible())
            return;
        feed.update(juce::Time::getMillisecondCounterHiRes());
        if (last == feed.revision)
            return;
        last = feed.revision;
        unsigned mask = channel < 0 ? 0xffffu : 255u << (channel * 8);
        bool changed = false;
        for (size_t i = 0; i < trace.size(); ++i)
            changed |= ((trace[i] ^ feed.trace[i]) & mask) != 0;
        trace = feed.trace;
        if (changed)
            repaint();
    }
    void paint(Graphics &g) override {
        const int h = channel < 0 ? 28 : getHeight() - 1;
        for (int j = 0; j < (channel < 0 ? 2 : 1); ++j) {
            int y = 39 * j;
            g.setColour(Colour(0xff505458));
            g.fillRoundedRectangle(0, y + 1, getWidth(), h, 2);
            g.setColour(Colour(0xff070f10));
            g.fillRoundedRectangle(0, y, getWidth(), h, 2);
            g.setColour(phosphor.withAlpha(.1f));
            for (int x = 6; x < getWidth() - 10; x += 13)
                g.drawVerticalLine(x, y + 3, y + h - 3);
            g.drawHorizontalLine(y + h / 2, 4, getWidth() - 12);
            Path wave;
            bool pen = false;
            float level = 0;
            for (unsigned i = 0; i < trace.size(); ++i) {
                int raw = (trace[i] >> (8 * (channel < 0 ? j : channel))) & 255;
                float value = raw ? (raw - 128) / 127.f : 0.f;
                float x = 4 + i * (getWidth() - 18.f) / (trace.size() - 1);
                if (channel == 3)
                    value = 2 * value - 1;
                float v = y + h * .5f - (h * .5f - 4.5f) * value;
                if (raw) {
                    if (pen)
                        wave.lineTo(x, v);
                    else
                        wave.startNewSubPath(x, v);
                }
                pen = raw != 0;
                level = raw ? .5f + .5f * value : 0.f;
            }
            for (float w : {5.f, 2.7f, 1.15f}) {
                g.setColour(phosphor.withAlpha(w > 2 ? .11f : .98f));
                g.strokePath(wave, PathStrokeType(w, PathStrokeType::curved, PathStrokeType::rounded));
            }
            float cx = getWidth() - 7, cy = y + h * .5f;
            g.setColour(phosphor.withAlpha(.24f * level));
            g.fillEllipse(cx - 5, cy - 5, 10, 10);
            g.setColour(phosphor.withAlpha(.10f + .90f * level));
            g.fillEllipse(cx - 2.5f, cy - 2.5f, 5, 5);
        }
    }
};
