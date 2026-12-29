// Included inside namespace ember. One independent processor per stereo channel.
struct DirtStage {
    struct Path {
        int mode = -1;
        float last = 0, held = 0, tone = 0, dc = 0, clock = 0;
        float process(float x, const Patch &p, float lp, float block) {
            const float drive = p[Dirt];
            if (mode == 0) {
                tone += lp * (sat(x * (1 + 14 * drive)) - tone);
                return .62f * tone;
            }
            float y = 0;
            if (mode == 6) {
                if (clock <= 0) {
                    const float steps = std::exp2(p[CrushBits] - 1);
                    held = std::round(clamp(x * (1 + 9 * drive), -1.f, 1.f) * steps) / steps;
                    clock += p[CrushHold];
                }
                clock -= 1;
                y = held;
            } else {
                const float gain = 1 + 30 * drive * drive;
                const float bias = .45f * p[DirtBias];
                const float shape = p[DirtShape];
                const float ceiling = 1 - .78f * shape;
                auto transfer = [&](float u) {
                    switch (mode) {
                    case 1: return ceiling * sat(u / ceiling);
                    case 2: return clamp(u, -ceiling, ceiling);
                    case 3: return u / (1 + (.45f + shape) * std::abs(u));
                    case 4: return sat(u * (u > 0 ? 1 + 2 * shape : 1 - .7f * shape));
                    case 5: {
                        float gate = clamp((std::abs(u - bias) - .35f * shape * shape) * 24, 0.f, 1.f);
                        return gate * sat(7 * u);
                    }
                    default: return 1 - 4 * std::abs(wrap(.25f * u * (1 + 3 * shape) + .25f) - .5f);
                    }
                };
                // Keep silence silent even during bias automation.
                float offset = transfer(bias);
                for (int n = 1; n <= 4; ++n)
                    y += transfer((last + (x - last) * (.25f * n)) * gain + bias) - offset;
                last = x;
                y *= .25f;
            }
            dc += block * (y - dc);
            tone += lp * (y - dc - tone);
            return .55f * tone;
        }
    } current, previous;
    float low = 0, fade = 1;
    float tick(float x, const Patch &p, float sr, float hp, float lp, float block) {
        if (p[DirtHP] <= .01f) low = 0;
        else low += hp * (x - low);
        const float input = p[DirtHP] > .01f ? x - low : x;
        const int mode = int(p[DirtModel]);
        if (current.mode < 0)
            current.mode = mode;
        if (current.mode != mode && fade >= 1) {
            previous = current;
            current = Path{};
            current.mode = mode;
            fade = 0;
        }
        if (mode == 0 && fade >= 1 && p[DirtMix] == 1 && p[DirtTrim] == 0)
            return x + p[OnDirt] * p[Dirt] * (current.process(input, p, lp, block) - x);
        auto delta = [&](Path &path) {
            float wet = path.process(input, p, lp, block);
            return (path.mode == 0 ? p[Dirt] : 1.f) * (wet - x);
        };
        float diff = delta(current);
        if (fade < 1) {
            diff = fade * diff + (1 - fade) * delta(previous);
            fade += 200 / sr;
        }
        float trim = std::exp2(p[DirtTrim] / 6.0206f);
        return x + p[OnDirt] * ((trim - 1) * x + trim * p[DirtMix] * diff);
    }
};
