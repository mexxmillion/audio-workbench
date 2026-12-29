#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace ember {
// The nearest scale tone (lower wins a tie) is degree zero for each held note.
inline int scaleNote(int note, int offset, int root, int scale) {
    constexpr const char *tones[] = {"0123456789ab", "024579b", "023578a", "023578b", "023579b", "02479",
                                     "0357a",        "023579a", "024579a", "013578a", "03567a"};
    auto allowed = [&](int n) {
        char key = "0123456789ab"[(n + 240 - root) % 12];
        for (auto t = tones[scale]; *t; ++t)
            if (*t == key)
                return true;
        return false;
    };
    for (int d = 1; !allowed(note); ++d) {
        if (allowed(note - d))
            note -= d;
        else if (allowed(note + d))
            note += d;
    }
    for (int i = 0; i < std::abs(offset); ++i)
        do {
            note += offset > 0 ? 1 : -1;
        } while (!allowed(note));
    while (note < 0)
        note += 12;
    while (note > 127)
        note -= 12;
    return note;
}
struct PatternClock {
    int position[2]{-1, -1}, cursor = -1, repeats = 0, note = 0;
    double interval = 0, remaining = 0, gate = 0;
    float velocity = 0, aim[2]{}, lane[2]{};
    bool tie = false;
    uint32_t random = 17;
    void schedule(double len, int hits, float fraction, bool tied) {
        tie = tied;
        repeats = hits - 1;
        remaining = interval = len / hits;
        gate = interval * std::min(.99f, fraction);
    }
    bool repeatDue() {
        if (!repeats || --remaining > 0)
            return false;
        --repeats;
        remaining += interval;
        return true;
    }
    bool passes(float chance) {
        random = 1664525u * random + 1013904223u;
        return (random >> 8) * (100.0 / 16777216) < chance;
    }
};

} // namespace ember
