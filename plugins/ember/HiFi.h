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
