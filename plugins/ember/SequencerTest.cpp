#include "Engine.h"
#include <cassert>
#include <cstdio>
using namespace ember;
int main() {
    assert(scaleNote(60, 3, 0, 1) == 65 && scaleNote(60, 5, 0, 1) == 69);
    assert(scaleNote(60, -1, 0, 3) == 59 && scaleNote(60, 2, 0, 3) == 63);
    assert(scaleNote(60, 5, 0, 5) == 72 && scaleNote(60, 1, 0, 6) == 63);
    for (int scale = 0; scale <= 10; scale++)
        for (int root = 0; root < 12; root++)
            for (int note = 0; note <= 127; note++)
                for (int offset : {-24, -3, 0, 5, 24}) {
                    int out = scaleNote(note, offset, root, scale);
                    assert(out >= 0 && out <= 127 && scaleNote(out, 0, root, scale) == out);
                }
    for (int rate : {32000, 48000, 96000}) {
        Engine e;
        auto &p = e.target;
        p = preset(9);
        p[Arp] = p[OnArp] = p[SeqEnable] = p[Oct] = 1;
        p[SeqLength] = 12;
        p[SeqLoopA] = 7;
        p[SeqLoopB] = 5;
        p[Rate] = 3;
        p[Swing] = 0;
        p[cellId(0, Duration)] = 4;
        p[cellId(0, Repeats)] = 4;
        p[cellId(1)] = 2;
        p[cellId(2, Probability)] = 0;
        p[cellId(3)] = 1;
        p[cellId(0, LaneA)] = 75;
        p[cellId(4, Shift)] = 3;
        p[SeqScale] = 1;
        e.prepare(rate);
        int unit = rate / 8;
        auto run = [&](int n) {
            while (n--)
                e.arp(120);
        };
        run(42);
        e.note(60, 1);
        run(1);
        assert(e.playing == 60 && e.seq.cursor == 0 && e.seq.aim[0] == .75f);
        auto age = e.counter;
        run(2 * unit);
        assert(e.counter == age + 3 && e.playing == 60 && e.seq.cursor == 1);
        run(unit);
        assert(e.playing == -1 && e.seq.cursor == 2);
        run(unit);
        assert(e.playing == -1);
        run(unit);
        assert(e.playing == 65);
        run(unit * 8);
        assert(e.seq.cursor == 0 && e.seq.position[0] == 5 && e.seq.position[1] == 2);
        e.note(60, 0);
        assert(e.playing == -1 && !e.seq.repeats);
        p[Latch] = 1;
        e.update();
        e.note(60, 1);
        run(1);
        e.note(60, 0);
        run(20);
        e.note(72, 1);
        run(1);
        assert(e.playing == 72 && e.seq.cursor == 0);
        e.panic();
        assert(!e.seq.repeats && e.seq.cursor == -1);
        p[SeqLength] = 32;
        p[MpeZone] = 1;
        p[Latch] = 0;
        e.syncPatch();
        e.note(60, 1, 2);
        e.note(64, 1, 3);
        run(1);
        assert(e.arpChannel == 2 && e.voices[0].channel == 2);
        run(unit * 32);
        assert(e.seq.cursor == 31);
        run(unit);
        assert(e.seq.cursor == 0);
        e.panic();
        p[Arp] = 0;
        e.syncPatch();
        e.note(60, .8f, 2);
        e.note(60, .7f, 3);
        e.members[2].bend = .25f;
        e.members[3].pressure = 1;
        e.members[3].slide = .5f;
        float out[2];
        for (int j = 0; j < rate / 10; j++)
            e.render(out);
        assert(e.voices[0].memberPitch > 11.99f && e.voices[1].memberPitch == 0);
        assert(e.voices[0].memberSlide == 0 && e.voices[1].memberSlide > .49f);
        assert(e.voices[0].memberPressure == 0 && e.voices[1].memberPressure > .99f);
        e.note(60, 0, 2);
        assert(!e.voices[0].on && e.voices[1].on);
        e.sustain(true);
        e.note(60, 0, 3);
        assert(e.voices[1].on);
        e.sustain(false);
        assert(!e.voices[1].on && !e.held[60]);
    }
    puts("Scale, loop, latch replacement, ties, repeats, chance, MPE and pedal passed.");
}
