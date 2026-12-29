#include "Plugin.cpp"
#define CHECK(x)                                                                                                  \
    if (!(x)) {                                                                                                   \
        fprintf(stderr, "Failed line %d %s\n", __LINE__, #x);                                                     \
        return 1;                                                                                                 \
    }
int main() {
    ScopedJuceInitialiser_GUI init;
    CHECK(labelFor(PitchDepth) == "Pitch 2 depth" && labelFor(PitchSource) == "Pitch 2 source");
    Instrument synth;
    synth.prepareToPlay(48000, 512);
    auto folder = File::getCurrentWorkingDirectory().getChildFile("preset-test-" + Uuid().toString());
    Editor ed(synth, folder);
    ed.use(12);
    CHECK(ed.value(StackMode) && ed.value(Cascade));
    MemoryBlock solar;
    synth.getStateInformation(solar);
    ed.use(0);
    synth.setStateInformation(solar.getData(), int(solar.getSize()));
    CHECK(synth.patch == 12 && ed.value(SquareDepth) == 10);
    CHECK(ed.value(EnvTiming) == 1);
    for (int k = A; k <= FR; k++) {
        auto *param = synth.state.getParameter(idFor(k));
        float v = k == S || k == FS ? .5f : .2f;
        auto str = param->getText(param->convertTo0to1(v), 32);
        CHECK(std::abs(param->convertFrom0to1(param->getValueForText(str)) - v) < .0001f);
    }
    for (int b = 0; b < 5; b++)
        for (int src = 0; src < 3; src++)
            for (int depth : {-12, 0, 12}) {
                Engine e;
                e.target = preset(9);
                e.target[DigitalBank] = b == 4;
                e.target[Bank] = b % 4;
                e.target[FA] = .001f;
                e.target[FS] = 1;
                e.target[PitchSource] = src;
                if (src == 2) {
                    e.target[PitchDecay] = 5000;
                    e.target[PitchCurve] = -1;
                    e.target[FS] = 0;
                    e.target[FA] = 1;
                }
                e.target[PitchDepth] = depth;
                e.target[OnL1] = 1;
                e.target[Shape1] = 3;
                e.target[Delay1] = 0;
                e.target[L1] = 1;
                e.prepare(48000);
                e.update();
                e.note(69, 1);
                float o[2];
                for (int k = 0; k < 100; k++)
                    e.render(o);
                auto &voice = e.voices[0];
                float before = voice.pa;
                e.render(o);
                float hz = wrap(voice.pa - before) * 48000;
                CHECK(std::abs(hz - 440 * std::exp2(depth / 12.f)) < .25f);
                voice.lfo[0] = .75f;
                before = voice.pa;
                e.render(o);
                hz = wrap(voice.pa - before) * 48000;
                CHECK(std::abs(hz - 440 * std::exp2((src ? depth : -depth) / 12.f)) < .25f);
            }
    fprintf(stderr, "Pitch direction and source checks passed in all banks.\n");
    for (int id : {VelocityPitch, KeyPitch, PressurePitch, WheelPitch}) {
        for (int depth : {-12, 12}) {
            Engine e;
            e.target = preset(9);
            e.target[id] = depth;
            e.prepare(48000);
            e.pressure = id == PressurePitch ? 1.f : 0.f;
            e.wheel = id == WheelPitch ? 1.f : 0.f;
            int note = id == KeyPitch ? 84 : 69;
            e.note(note, id == VelocityPitch ? 1.f : 64.f / 127.f);
            float out[2];
            for (int k = 0; k < 3600; ++k)
                e.render(out);
            float phase = e.voices[0].pa;
            e.render(out);
            float measured = wrap(e.voices[0].pa - phase) * 48000;
            CHECK(std::abs(measured - 440 * std::exp2((note + depth - 69) / 12.f)) < .25f);
        }
    }
    for (int priority = 0; priority < 3; ++priority) {
        Engine e;
        e.target = preset(9);
        e.target[Mode] = 1;
        e.target[NotePriority] = priority;
        e.target[Glide] = .12f;
        e.target[GlideMode] = 1;
        e.prepare(48000);
        e.update();
        e.note(64, 1);
        CHECK(e.voices[0].pitch == 64);
        e.note(72, 1);
        e.note(60, 1);
        CHECK(e.voices[0].note == (priority == 2 ? 72 : 60));
        e.note(60, 0);
        CHECK(e.voices[0].note == (priority == 1 ? 64 : 72));
        e.note(72, 0);
        CHECK(e.voices[0].note == 64);
        e.note(64, 0);
        e.note(75, 1);
        CHECK(e.voices[0].pitch == 75);
    }
    for (int source = 0; source < 3; ++source) {
        Engine e;
        e.target = preset(9);
        e.target[OnL1] = e.target[OnL2] = 1;
        e.target[Shape1] = e.target[Shape2] = 3;
        e.target[Delay1] = e.target[Delay2] = 0;
        e.target[PitchRoute] = source;
        e.target[CrossL] = .5f;
        e.target[MixPitch] = 12;
        e.prepare(48000);
        e.note(69, 1);
        float out[2];
        for (int i = 0; i < 100; ++i)
            e.render(out);
        auto &voice = e.voices[0];
        voice.lfo[0] = .25f;
        voice.lfo[1] = .75f;
        float phase = voice.pa;
        e.render(out);
        CHECK(std::abs(wrap(voice.pa - phase) * 48000 - (source == 1   ? 880.f
                                                         : source == 2 ? 220.f
                                                                       : 440.f)) < .3f);
    }
    for (int retrig : {0, 1}) {
        Engine e;
        e.target = preset(9);
        e.target[Mode] = 1;
        e.target[MonoTrigger] = retrig;
        e.target[Glide] = .1f;
        e.target[GlideMode] = 1;
        e.prepare(48000);
        e.note(60, 1);
        float pair[2];
        for (int k = 0; k < 3000; ++k)
            e.render(pair);
        auto &v = e.voices[0];
        CHECK(v.amp.stage != 1);
        e.note(72, 1);
        CHECK(v.note == 72 && v.pitch == 60 && (v.amp.stage == 1) == bool(retrig));
        e.render(pair);
        CHECK(v.pitch > 60 && v.pitch < 72);
        e.note(72, 0);
        CHECK(v.note == 60);
    }
    for (int route : {1, 5, 6})
        for (int dest = MixPitch; dest <= MixPan; ++dest) {
            Engine dry, wet;
            auto p = preset(9);
            p[OnL1] = 1;
            p[WaveA] = 1;
            p[OnFilter] = 1;
            p[Cut] = 800;
            p[Delay1] = 0;
            p[Shape1] = 3;
            p[PitchRoute + dest - MixPitch] = route;
            dry.target = p;
            p[dest] = .6f;
            wet.target = p;
            dry.prepare(48000);
            wet.prepare(48000);
            dry.note(60, 1);
            wet.note(60, 1);
            double delta = 0;
            for (int k = 0; k < 5000; ++k) {
                float d[2], w[2];
                dry.render(d);
                wet.render(w);
                delta += std::abs(d[0] - w[0]) + std::abs(d[1] - w[1]);
            }
            CHECK(std::isfinite(delta) && delta > .01);
        }
    for (auto &tab : ed.tabs) {
        CHECK(tab.isVisible() && tab.getRight() <= ed.getWidth());
    }
    ed.change(Mode, 0);
    ed.controls[Mode].button.onClick();
    CHECK(ed.value(Mode) == 1 && ed.controls[NotePriority].button.isEnabled());
    ed.controls[Mode].button.onClick();
    CHECK(ed.value(Mode) == 0 && !ed.controls[NotePriority].button.isEnabled());
    bool seen[Count]{};
    auto snap = [&](String file) {
        auto image = ed.createComponentSnapshot(ed.getLocalBounds());
        FileOutputStream output(File::getCurrentWorkingDirectory().getChildFile(file));
        output.setPosition(0);
        output.truncate();
        PNGImageFormat().writeImageToStream(image, output);
    };
    {
        ed.use(9);
        for (int id : {OnL1, OnL2, LReset1, LReset2})
            ed.change(id, 1);
        ed.change(Reset3, 0);
        ed.change(Type2, 3);
        ed.change(Clock1, 3);
        ed.change(Wave3, 5);
        ed.tabs[2].onClick();
        auto &feed = ed.scopeFeed;
        auto checkMovement = [&]() {
            for (int j = 0; j < 3; ++j) {
                unsigned mask = 255u << (8 * j);
                if (!std::any_of(feed.trace.begin(), feed.trace.end(),
                                 [&](unsigned x) { return (x & mask) != (feed.trace.front() & mask); }))
                    return false;
            }
            return std::all_of(feed.trace.begin(), feed.trace.end(), [](unsigned x) { return !(x >> 24); });
        };
        feed.update(1000);
        CHECK(checkMovement());
        auto before = feed.trace;
        feed.update(1100);
        CHECK(feed.trace != before);
        synth.prepareToPlay(48000, 512);
        AudioBuffer<float> block(2, 512);
        MidiBuffer empty;
        for (int i = 0; i < 60; ++i) {
            synth.processBlock(block, empty);
            CHECK(block.getMagnitude(0, 512) == 0);
        }
        ed.lfoDisplay.timerCallback();
        for (auto &scope : ed.scopes)
            scope.timerCallback();
        CHECK(checkMovement());
        CHECK(ed.scopes[0].trace == ed.lfoDisplay.trace);
        snap("FreeRunning.png");
        before = feed.trace;
        feed.update(feed.updated + 130);
        CHECK(feed.trace != before && checkMovement());
        ed.change(LReset1, 2);
        ed.change(LReset2, 0);
        ed.change(Retrig, 1);
        ed.change(Reset3, 1);
        feed.update(feed.updated + 600);
        CHECK(feed.trace.back() == 0);
        ed.change(Retrig, 0);
        feed.update(feed.updated + 600);
        CHECK((feed.trace.back() & 0xff00u) && !(feed.trace.back() & 0xffff00ffu));
        ed.change(OnL2, 0);
        feed.update(feed.updated + 600);
        CHECK(feed.trace.back() == 0);
        synth.reset();
        ed.tabs[0].onClick();
    }
    ed.use(12);
    {
        AudioBuffer<float> output(2, 512);
        MidiBuffer notes;
        for (int note : {48, 55, 62, 67})
            notes.addEvent(MidiMessage::noteOn(1, note, .85f), 0);
        for (int i = 0; i < 54; ++i)
            synth.processBlock(output, notes);
        ed.timerCallback();
        auto now = ed.stereo.last + 33;
        ed.stereo.sample(now);
        CHECK(ed.stereo.channels[0].level > -48 && ed.stereo.channels[1].level > -48);
        ed.lfoDisplay.timerCallback();
        auto &trace = ed.lfoDisplay.trace;
        CHECK(trace.back() && trace[0] != trace[30]);
        CHECK((trace.back() & 255) && (trace.back() >> 8));
        snap("HiFi.png");
        ed.change(OnL1, 0);
        synth.processBlock(output, notes);
        ed.lfoDisplay.timerCallback();
        CHECK(!(trace.back() & 255) && (trace.back() >> 8));
        ed.change(OnL1, 1);
        ed.tabs[2].onClick();
        ed.change(PitchRoute, 5);
        ed.change(MixPitch, -2);
        ed.change(PitchAttack, 40);
        ed.change(PitchDecay, 310);
        ed.change(AuxSustain, .3f);
        notes.clear();
        notes.addEvent(MidiMessage::noteOn(1, 73, .9f), 0);
        for (int i = 0; i < 37; ++i)
            synth.processBlock(output, notes);
        ed.timerCallback();
        for (auto &scope : ed.scopes) {
            scope.timerCallback();
            CHECK(scope.isVisible());
        }
        CHECK((ed.scopes[2].trace.back() >> 16 & 255) != (ed.scopes[2].trace[24] >> 16 & 255));
        CHECK((ed.scopes[3].trace.back() >> 24) != (ed.scopes[3].trace[24] >> 24));
        snap("Aux.png");
        for (int id : {Wave3, Type1, Type2, LReset1, LReset2, Reset3}) {
            int savedIndex = int(ed.value(id));
            auto &group = ed.controls[id];
            for (int k = 0; k <= group.otherKeys.size(); ++k) {
                CHECK(group.key(k).isVisible());
                group.key(k).onClick();
                CHECK(ed.value(id) == k && group.key(k).getToggleState());
            }
            group.key(savedIndex).onClick();
        }
        for (int id : {Rate, Clock1, Clock2, Clock3, DSync, ChorusSync, PhaserSync, EchoSync, PreSync, WowSync,
                       TideModSync, MoonModSync}) {
            auto &ctl = ed.controls[id];
            auto &dial = ctl.knob;
            float saved = ed.value(id);
            bool ascending = id == DSync || id == EchoSync || id == PreSync;
            float previous = ascending ? 0 : 100;
            auto durations = id == Rate ? arpBeats : ascending ? timeBeats : cycleBeats;
            for (int k = 0; k <= int(dial.getMaximum()); ++k) {
                int index = ctl.division->choice(k);
                ed.change(id, index);
                CHECK(dial.getValue() == k);
                CHECK(dial.getTextFromValue(k) == formatted(id, index));
                CHECK(ascending ? durations[index] > previous : durations[index] < previous);
                previous = durations[index];
            }
            ed.change(id, saved);
        }
        ed.timerCallback();
        auto &arpDial = ed.controls[Rate].knob;
        ed.change(Rate, 11);
        arpDial.onDragStart();
        CHECK(ed.bubble.amount.startsWith("1/8 D"));
        snap("Division.png");
        arpDial.onDragEnd();
        ed.change(Rate, 3);
        for (int id : {Arp, Rate, Clock1, Clock2, Clock3}) {
            bool tempoDial = id == Clock1 || id == Clock2 || id == Clock3;
            if (tempoDial && !ed.value(id))
                ed.beatKey(id).onClick();
            auto &dial = ed.controls[id].knob;
            auto original = ed.value(id);
            CHECK(dial.isVisible() && dial.getInterval() == 1);
            auto *division = ed.controls[id].division.get();
            dial.setValue(division ? division->position(2) : 2, sendNotificationSync);
            ed.timerCallback();
            CHECK(ed.value(id) == 2);
            if (id == Clock3)
                CHECK(!ed.controls[Rate3].knob.isVisible());
            if (tempoDial) {
                ed.beatKey(id).onClick();
                CHECK(!ed.value(id));
                ed.beatKey(id).onClick();
                CHECK(ed.value(id) == 2);
                ed.beatKey(id).onClick();
            } else
                dial.setValue(division ? division->position(int(original)) : original, sendNotificationSync);
            ed.timerCallback();
        }
        for (int id : {Type1, Type2, Wave3})
            ed.controls[id].key(id == Wave3 ? 5 : 3).onClick();
        for (int i = Detail1; i <= Smooth3; ++i) {
            CHECK(ed.controls[i].knob.isVisible());
            seen[i] = true;
        }
        ed.beatKey(Clock1).onClick();
        ed.beatKey(Clock3).onClick();
        for (int i = 0; i < 60; ++i)
            synth.processBlock(output, notes);
        for (auto &scope : ed.scopes)
            scope.timerCallback();
        ed.lfoDisplay.timerCallback();
        snap("Chaos.png");
        ed.beatKey(Clock1).onClick();
        ed.beatKey(Clock3).onClick();
        for (int id : {Type1, Type2, Wave3})
            ed.controls[id].key(0).onClick();
        for (int id : {Clock1, Clock2, Clock3})
            seen[id] = true;
        ed.change(MixPitch, 0);
        for (int id : {PitchRoute, CutRoute, LevelRoute, WidthRoute, PanRoute}) {
            auto &choice = ed.controls[id].choice;
            CHECK(choice.getItemText(5).equalsIgnoreCase("Env 3"));
            CHECK(choice.getItemText(6).equalsIgnoreCase("LFO 3"));
            choice.setSelectedId(7, sendNotificationSync);
            CHECK(ed.value(id) == 6);
            ed.change(id, 0);
        }
        ed.tabs[0].onClick();
        snap("PitchSound.png");
        ed.change(PitchEnv, 0);
        ed.stereo.sample(now + 300);
        CHECK(ed.stereo.channels[0].peak > ed.stereo.channels[0].level);
        ed.stereo.sample(now + 3000);
        CHECK(ed.stereo.channels[0].peak == -60);
        synth.outputPeaks.push(0, .95f);
        synth.outputPeaks.push(0, .42f);
        synth.outputPeaks.push(1, .1f);
        ed.stereo.sample(now + 3040);
        CHECK(ed.stereo.channels[0].level > -1 && std::abs(ed.stereo.channels[1].level + 20) < .01f);
        ed.stereo.sample(now + 6040);
        synth.reset();
    }
    for (int j : {0, 1, 2, 3, 4, 5, 6, 7}) {
        CHECK(ed.tabs[j].isVisible());
        ed.tabs[j].onClick();
        for (int id : {Mode, GlideMode, NotePriority, MonoTrigger}) {
            CHECK(ed.controls[id].button.isVisible());
        }
        for (int id : {MixPitch, MixCut, MixLevel, MixWidth, MixPan, CrossL, Glide}) {
            CHECK(ed.controls[id].knob.isVisible());
        }
        CHECK(ed.page == j);
        if (j == 6) {
            CHECK(ed.controls[Touch].knob.isVisible());
            for (int k = 0; k < 14; ++k) {
                auto &v = ed.controls[VelocityMap + k].knob;
                auto &key = ed.controls[KeyMap + k].knob;
                CHECK(v.isVisible() && key.isVisible() && v.getY() == key.getY());
                CHECK(v.getX() + 533 == key.getX());
            }
            for (int id : {Vel, FilterVel, FilterKey, AddDepth, Bend, Vib, VelocityPitch, KeyPitch, PressurePitch,
                           WheelPitch}) {
                CHECK(ed.controls[id].knob.isVisible());
            }
            MidiBuffer events;
            events.addEvent(MidiMessage::noteOn(1, 60, (uint8)103), 0);
            events.addEvent(MidiMessage::channelPressureChange(1, 72), 2);
            events.addEvent(MidiMessage::controllerEvent(1, 1, 38), 3);
            events.addEvent(MidiMessage::pitchWheel(1, 12288), 4);
            AudioBuffer<float> block(2, 128);
            synth.processBlock(block, events);
            ed.timerCallback();
            CHECK(ed.meters[0] == 103 && ed.meters[1] == 72 && ed.meters[2] == 38);
            CHECK(ed.pitchWheel.position == .5f && std::abs(ed.modWheel.position - 38.f / 127) < .001f);
            ed.pitchWheel.held = ed.modWheel.held = true;
            ed.pitchWheel.send(-1);
            ed.modWheel.send(.75f);
            synth.processBlock(block, events);
            CHECK(synth.engine.bend == -1 && synth.engine.wheel == .75f);
            ed.pitchWheel.release();
            ed.modWheel.release();
            synth.processBlock(block, events);
            ed.timerCallback();
            CHECK(synth.engine.bend == 0 && synth.engine.wheel == .75f);
            CHECK(ed.pitchWheel.position == 0 && ed.meters[2] == 95);
            synth.reset();
        }
        snap("Panel" + String(j) + ".png");
        if (j == 6)
            synth.prepareToPlay(48000, 512);
        for (int i = 0; i < SeqEnable; i++) {
            auto &c = ed.controls[i];
            seen[i] |= c.button.isVisible() || c.knob.isVisible() || c.choice.isVisible();
        }
    }
    ed.use(0);
    ed.tabs[6].onClick();
    ed.controls[VelocityMap + 8].knob.setValue(.25, sendNotificationSync);
    ed.controls[VelocityMap + 1].knob.setValue(.2, sendNotificationSync);
    CHECK(std::abs(ed.value(VelocityMap + 8) - .25f) < .001f && std::abs(ed.value(VelocityMap + 1) - .2f) < .001f);
    snap("Dynamics.png");
    CHECK(ed.routes[2].isVisible() && ed.routes[2].getButtonText().contains("Cutoff"));
    ed.routes[2].onClick();
    CHECK(ed.page == 4 && !ed.routes[2].isVisible());
    ed.use(12);
    ed.tabs[0].onClick();
    auto travel = [&](int id) {
        auto &s = ed.controls[id].knob;
        return s.isVertical()
                   ? std::abs(s.getPositionOfValue(s.getMaximum()) - s.getPositionOfValue(s.getMinimum()))
                   : 0.f;
    };
    CHECK(travel(Cut) >= 120 && travel(Env) == travel(Cut));
    ed.controls[Cascade].choice.setSelectedId(1, sendNotificationSync);
    ed.timerCallback();
    CHECK(!ed.value(Cascade) && !ed.controls[Cut].knob.isVertical());
    ed.controls[RatioA].knob.setValue(-1, sendNotificationSync);
    CHECK(ed.value(RatioA) == -1 && formatted(RatioA, -1) == "16 ft");
    ed.use(0);
    for (int b = 0; b <= 3; b++) {
        ed.change(Bank, b);
        ed.change(Mixer, b ? b - 1 : 3);
        ed.change(Model, b ? b - 1 : 3);
        for (int j = 0; j < 2; j++) {
            ed.change(StyleA + j, b ? b - 1 : 0);
            ed.change(Type1 + j, b ? b - 1 : 0);
        }
        for (int page : {0, 1, 2, 6}) {
            ed.tabs[page].onClick();
            if (page == 0 && b == 2) {
                auto &noise = ed.controls[Noise].knob;
                printf("Travel in pixels: Filter %.0f, ADSR %.0f, Noise %.0f\n", travel(Env), travel(A),
                       travel(Noise));
                CHECK(travel(Env) >= 120 && travel(Env) == travel(Cut) && travel(Track) == travel(Cut));
                for (int id = A; id <= FR; ++id) {
                    CHECK(travel(id) >= 130);
                }
                CHECK(travel(Noise) >= 100);
                CHECK(noise.isVertical() && !noise.getSliderSnapsToMousePosition());
                CHECK(noise.getMouseDragSensitivity() == 300);
                CHECK(std::abs(noise.proportionOfLengthToValue(.1) - .01) < 1.e-6);
                CHECK(std::abs(noise.proportionOfLengthToValue(.5) - .25) < 1.e-6);
                CHECK(std::abs(noise.valueToProportionOfLength(.01) - .1) < 1.e-6);
                noise.setValue(.015, sendNotificationSync);
                CHECK(std::abs(synth.state.getParameter(idFor(Noise))->getValue() - .015f) < 1.e-6f);
            }
            if (page == 0 && b == 3) {
                auto &noise = ed.controls[Noise].knob;
                CHECK(!noise.isVertical() && std::abs(noise.getValue() - .015) < 1.e-6);
            }
            if (page == 2 && b == 2)
                snap("Stepped.png");
            if (!page)
                snap("Module" + String(b) + ".png");
            for (int i = 0; i < SeqEnable; i++) {
                auto &c = ed.controls[i];
                seen[i] |= c.button.isVisible() || c.knob.isVisible() || c.choice.isVisible();
            }
        }
    }
    ed.use(0);
    ed.tabs[0].onClick();
    auto &attack = ed.controls[A].knob;
    attack.onDragStart();
    attack.setValue(.1234, sendNotificationSync);
    CHECK(ed.bubble.isVisible() && ed.bubble.amount == "123.4 ms");
    snap("Popup.png");
    attack.onDragEnd();
    CHECK(ed.bubble.isVisible());
    ed.hideAt = 0;
    ed.timerCallback();
    CHECK(!ed.bubble.isVisible());
    CHECK(formatted(FS, .725f) == "72.5%" && formatted(FR, 1.75f) == "1.750 s");
    ed.tabs[6].onClick();
    ed.change(VelocityMap + 1, .375);
    ed.change(KeyMap + 8, -.4);
    MemoryBlock maps;
    synth.getStateInformation(maps);
    ed.use(9);
    CHECK(ed.value(VelocityMap + 1) == 0);
    synth.setStateInformation(maps.getData(), int(maps.getSize()));
    CHECK(std::abs(ed.value(KeyMap + 8) + .4) < .001 && ed.value(VelocityMap + 1) == .375f);
    ed.use(10);
    ed.tabs[0].onClick();
    snap("Hybrid.png");
    CHECK(ed.value(Bank) == 1 && ed.value(Mixer) == 1 && ed.value(Model) == 2);
    ed.controls[Bank].choice.setSelectedId(3, sendNotificationSync);
    ed.timerCallback();
    CHECK(ed.value(Bank) == 2 && ed.value(Mixer) == 1 && ed.value(Model) == 2);
    auto record = [&]() {
        for (int i = 0; i < SeqEnable; i++) {
            auto &c = ed.controls[i];
            seen[i] |= c.button.isVisible() || c.knob.isVisible() || c.choice.isVisible();
        }
    };
    ed.tabs[11].onClick();
    auto &grid = ed.grid;
    auto orig = grid.snapshot();
    CHECK(grid.isVisible() && grid.mode.isVisible());
    grid.mode.onClick();
    CHECK(ed.enabled(OnArp) && ed.value(SeqEnable));
    seen[SeqEnable] = true;
    grid.row = 9;
    grid.initial = 16;
    seen[SeqLength] = grid.get(SeqLength) == 16;
    for (int j = 0; j < 4; j++) {
        if (j >= 2) {
            grid.lanes[j + 3].onClick();
            grid.shorter.onClick();
            seen[SeqLoopA + j - 2] = grid.length(j + 5) == 15;
        }
        seen[grid.ids[j]] = grid.picks[j].isVisible();
    }
    grid.lanes[0].onClick();
    ed.change(SeqLength, 32);
    grid.picks[1].setSelectedItemIndex(3, sendNotificationSync);
    for (int c = 0; c < 32; c++)
        for (int r = 0; r < 9; r++) {
            grid.row = r;
            grid.last = -1;
            grid.initial = int(specs[cellId(c, r)].init);
            grid.paintMode = 0;
            grid.edit(c, r < 2 ? grid.top : 300);
            seen[cellId(c, r)] =
                grid.column(grid.edge(c, 32)) == c && grid.get(cellId(c, r)) >= specs[cellId(c, r)].lo;
        }
    grid.apply(orig);
    grid.mode.onClick();
    ed.change(SeqScale, 3);
    for (int c = 0; c < 16; c++) {
        ed.change(cellId(c, Shift), c % 6);
        ed.change(cellId(c, LaneA), roundToInt(65 * std::sin(c * .7)));
        ed.change(cellId(c, LaneB), c % 2 ? 40 : -40);
        ed.change(cellId(c, Intensity), c % 4 ? 85 : 120);
        if (c % 4 == 3)
            ed.change(cellId(c, Probability), 65);
    }
    ed.change(cellId(3), 1);
    ed.change(cellId(6), 2);
    ed.change(cellId(14, Repeats), 3);
    ed.timerCallback();
    grid.timerCallback();
    snap("Sequence.png");
    ed.change(SeqLength, 12);
    ed.change(SeqLoopA, 7);
    grid.lanes[5].onClick();
    CHECK(grid.column(1047) == 11 && grid.column(1047, LaneA) == 6);
    snap("Loops.png");
    CHECK(folder.createDirectory().wasOk());
    auto pattern = folder.getChildFile("share.emberseq");
    auto full = folder.getChildFile("full.json");
    auto fullData = ed.browser.snapshot();
    SoundEntry exported;
    CHECK(ed.browser.writeSound(full, "Sequence", "Keys", fullData) && ed.browser.read(full, exported) &&
          exported.data == fullData);
    MemoryBlock project;
    synth.getStateInformation(project);
    ed.change(SeqLength, 5);
    synth.setStateInformation(project.getData(), int(project.getSize()));
    CHECK(grid.get(SeqLength) == 12 && grid.get(SeqLoopA) == 7);
    CHECK(grid.writePattern(pattern));
    auto savedPattern = grid.snapshot();
    grid.operate(3);
    auto cleared = grid.snapshot();
    CHECK(cleared != savedPattern);
    grid.more.onClick();
    CHECK(grid.get(SeqLength) == 13);
    grid.actions[4].onClick();
    CHECK(grid.snapshot() == cleared);
    ed.undo.onClick();
    CHECK(grid.snapshot() == savedPattern);
    ed.redo.onClick();
    CHECK(grid.snapshot() == cleared);
    auto point = Point<float>(grid.left + 3, grid.top + 1);
    auto eventAt = [&](Point<float> pos) {
        return MouseEvent(Desktop::getInstance().getMainMouseSource(), pos, ModifierKeys::leftButtonModifier, 1, 0,
                          0, 0, 0, &grid, &grid, Time::getCurrentTime(), point, Time::getCurrentTime(), 1,
                          pos != point);
    };
    auto first = eventAt(point), last = eventAt(point.translated(80, 15));
    grid.mouseDown(first);
    ed.mouseDown(first.getEventRelativeTo(&ed));
    grid.mouseDrag(last);
    ed.mouseUp(last.getEventRelativeTo(&ed));
    CHECK(grid.get(cellId(0, Shift)) == 7 && grid.get(cellId(1, Shift)) == 6 && !ed.redo.isEnabled());
    ed.undo.onClick();
    CHECK(grid.snapshot() == cleared);
    CHECK(grid.readPattern(pattern) && grid.snapshot() == savedPattern);
    CHECK(pattern.replaceWithText("{}") && !grid.readPattern(pattern) && grid.snapshot() == savedPattern);
    grid.apply(orig);
    ed.tabs[5].onClick();
    ed.change(OnChorus, 0);
    ed.change(Bypass, 1);
    for (int k = 0; k < 5; ++k) {
        auto &key = ed.controls[ChorusModel].key(k);
        CHECK(key.isVisible());
        key.onClick();
        CHECK(ed.value(ChorusModel) == k && key.getToggleState() && ed.enabled(OnChorus) && ed.enabled(Bypass));
        CHECK(ed.controls[ChorusTone].knob.isVisible() == (k > 0 && k < 4));
        CHECK(ed.controls[Speed].knob.isVisible() == (k == 0 || k == 4));
        record();
        if (k == 2)
            snap("JChorus.png");
        if (k == 4)
            snap("CEChorus.png");
    }
    ed.change(EchoEngine, 0);
    ed.change(VerbEngine, 0);
    ed.timerCallback();
    for (int id : {ChorusSync, PhaserSync, DSync, EchoSync, PreSync, WowSync}) {
        CHECK(ed.beatKey(id).isVisible());
        if (!ed.value(id))
            ed.beatKey(id).onClick();
        CHECK(ed.controls[id].knob.isVisible());
        record();
    }
    snap("BeatFX.png");
    for (int id : {ChorusSync, PhaserSync, DSync, EchoSync, PreSync, WowSync})
        ed.beatKey(id).onClick();
    record();
    for (int k = 0; k < 8; k++) {
        CHECK(ed.dirtKeys[k].isVisible());
        ed.dirtKeys[k].onClick();
        CHECK(ed.value(DirtModel) == k && ed.enabled(OnDirt) && ed.enabled(Bypass));
        CHECK(ed.controls[CrushBits].knob.isVisible() == (k == 6));
        CHECK(ed.controls[DirtBias].knob.isVisible() == (k != 0 && k != 6));
        seen[DirtModel] = true;
        record();
        if (k == 4)
            snap("Distortion.png");
    }
    ed.tabs[0].onClick();
    ed.controls[Bank].choice.setSelectedId(5, sendNotificationSync);
    ed.controls[Mixer].choice.setSelectedId(6, sendNotificationSync);
    CHECK(ed.value(DigitalBank) == 1 && ed.value(BusModel) == 2);
    seen[DigitalBank] = seen[BusModel] = true;
    ed.use(13);
    ed.tabs[0].onClick();
    record();
    snap("Glass.png");
    ed.tabs[8].onClick();
    record();
    ed.change(HPMode, 1);
    ed.timerCallback();
    record();
    ed.use(14);
    record();
    snap("Bite.png");
    ed.tabs[9].onClick();
    for (int kind = 0; kind < 2; kind++) {
        ed.spaceSelect.setSelectedId(1 + kind, sendNotificationSync);
        for (int n = 0; n < 16; n++) {
            ed.program.setSelectedId(n + 1, sendNotificationSync);
            for (int j = 0; j < 32; j++) {
                int id = kind ? MoonHallIIIds[j] : TideEchoIIIds[j];
                float expected = kind ? MoonHallIIBank[n][j] : TideEchoIIBank[n][j];
                CHECK(std::abs(spaceNative(id, ed.value(id)) - expected) < .05f);
            }
        }
        record();
        snap(kind ? "Hall.png" : "Tide.png");
        ed.beatKey(TideModSync + kind).onClick();
        CHECK(ed.controls[TideModSync + kind].knob.isVisible());
        record();
        ed.beatKey(TideModSync + kind).onClick();
    }
    ed.tabs[10].onClick();
    auto &bank = ed.browser;
    CHECK(bank.rows.size() == presetCount);
    bank.filters[5].onClick();
    CHECK(bank.rows.size() == 2);
    ed.next.onClick();
    CHECK(synth.patch == 5);
    ed.next.onClick();
    CHECK(synth.patch == 12);
    ed.use(14);
    bank.query.setText("solar", false);
    bank.rebuild();
    CHECK(bank.rows.size() == 1);
    bank.query.setText("", false);
    bank.filters[0].onClick();
    bank.selectCurrent();
    snap("Presets.png");
    ed.tabs[9].onClick();
    ed.recallSpace(12);
    ed.tabs[10].onClick();
    bank.title.setText("Warm Test", false);
    bank.tag.setSelectedId(2, dontSendNotification);
    ed.change(PitchSource, 1);
    ed.change(PitchDepth, -3.75f);
    ed.change(PressureCut, 2.f);
    ed.change(WheelVib, .5f);
    ed.change(WheelPitch, 7.f);
    ed.change(MixCut, 2.f);
    ed.change(CutRoute, 2);
    ed.change(MonoTrigger, 1);
    ed.tabs[1].onClick();
    CHECK(!ed.controls[PitchAttack].knob.isVisible());
    ed.tabs[2].onClick();
    for (int id : {PitchAttack, PitchDecay, AuxSustain, AuxRelease, PitchCurve, Rate3})
        CHECK(ed.controls[id].knob.isVisible());
    ed.change(PitchEnv, -14);
    ed.change(PitchCRoute, 5);
    ed.change(ThirdDirect + 4, 2);
    ed.change(AuxSustain, .27f);
    ed.timerCallback();
    for (int j = 0; j < 3; ++j) {
        CHECK(ed.pitchSelect.isVisible());
        record();
        ed.pitchSelect.onClick();
    }
    ed.tabs[0].onClick();
    for (int id : {PitchAttack, PitchDecay, AuxSustain, AuxRelease, PitchCurve, Rate3})
        CHECK(!ed.controls[id].knob.isVisible());
    ed.tabs[10].onClick();
    ed.change(DirtModel, 6);
    ed.change(CrushBits, 4);
    ed.change(DirtMix, .73f);
    ed.change(ChorusModel, 2);
    ed.change(ChorusTone, .33f);
    ed.change(Detail2, .67f);
    ed.change(PhaserSync, 8);
    ed.change(Wave3, 5);
    auto saved = bank.snapshot();
    bank.save.onClick();
    ed.timerCallback();
    CHECK(bank.rows.size() == 1 && bank.library.size() == presetCount + 1 && synth.patch == -1 &&
          bank.status.getText().startsWith("Saved"));
    auto file = bank.library.back().file;
    CHECK(file.existsAsFile());
    auto doc = JSON::parse(file.loadFileAsString());
    CHECK(int(doc["version"]) == 10);
    doc.getDynamicObject()->setProperty("version", 9);
    for (int i = MpeZone; i < Count; i++)
        doc["values"].getDynamicObject()->removeProperty(idFor(i));
    auto legacyFile = folder.getChildFile("v9.json");
    SoundEntry legacy9;
    CHECK(legacyFile.replaceWithText(JSON::toString(doc, false, 16)) && bank.read(legacyFile, legacy9) &&
          !legacy9.data[SeqEnable]);
    doc.getDynamicObject()->setProperty("version", 8);
    for (int i = ChorusModel; i < Count; ++i)
        doc["values"].getDynamicObject()->removeProperty(idFor(i));
    auto v8 = folder.getChildFile("v8.json");
    CHECK(v8.replaceWithText(JSON::toString(doc, false, 16)));
    SoundEntry legacy8;
    CHECK(bank.read(v8, legacy8) && legacy8.data[ChorusModel] == 0);
    doc.getDynamicObject()->setProperty("version", 7);
    for (int i = AuxSustain; i < Count; ++i)
        doc["values"].getDynamicObject()->removeProperty(idFor(i));
    auto v7 = folder.getChildFile("v7.json");
    CHECK(v7.replaceWithText(JSON::toString(doc, false, 16)));
    SoundEntry legacy7;
    CHECK(bank.read(v7, legacy7) && legacy7.data[PitchCRoute] == 5 && legacy7.data[AuxRelease] == 0);
    CHECK(std::abs(legacy7.data[PitchEnv] + 14) < .001 && legacy7.data[PitchDepth] == -3.75f);
    doc.getDynamicObject()->setProperty("version", 6);
    for (int i = PitchEnv; i < Count; ++i)
        doc["values"].getDynamicObject()->removeProperty(idFor(i));
    auto v6 = folder.getChildFile("v6.json");
    CHECK(v6.replaceWithText(JSON::toString(doc, false, 16)));
    SoundEntry legacy6;
    CHECK(bank.read(v6, legacy6) && legacy6.data[PitchEnv] == 0 && legacy6.data[PitchDecay] == 100);
    doc.getDynamicObject()->setProperty("version", 5);
    for (int i = DirtModel; i < Count; i++)
        doc["values"].getDynamicObject()->removeProperty(idFor(i));
    auto v5 = folder.getChildFile("v5.json");
    CHECK(v5.replaceWithText(JSON::toString(doc, false, 16)));
    SoundEntry legacy5;
    CHECK(bank.read(v5, legacy5) && legacy5.data[DirtModel] == 0 && legacy5.data[DirtMix] == 1);
    doc.getDynamicObject()->setProperty("version", 4);
    for (int i = MixPitch; i < Count; ++i)
        doc["values"].getDynamicObject()->removeProperty(idFor(i));
    auto v4 = folder.getChildFile("v4.json");
    CHECK(v4.replaceWithText(JSON::toString(doc, false, 16)));
    SoundEntry legacy4;
    CHECK(bank.read(v4, legacy4) && legacy4.data[MixCut] == 0 && legacy4.data[MonoTrigger] == 0);
    doc.getDynamicObject()->setProperty("version", 3);
    for (int i = VelocityPitch; i < Count; ++i)
        doc["values"].getDynamicObject()->removeProperty(idFor(i));
    auto v3 = folder.getChildFile("v3.json");
    CHECK(v3.replaceWithText(JSON::toString(doc, false, 16)));
    SoundEntry legacy3;
    CHECK(bank.read(v3, legacy3) && legacy3.data[WheelPitch] == 0 && legacy3.data[PressureCut] == 2.f);
    doc.getDynamicObject()->setProperty("version", 2);
    for (int i = PressureCut; i < Count; ++i)
        doc["values"].getDynamicObject()->removeProperty(idFor(i));
    auto v2 = folder.getChildFile("v2.json");
    CHECK(v2.replaceWithText(JSON::toString(doc, false, 16)));
    SoundEntry legacy2;
    CHECK(bank.read(v2, legacy2) && legacy2.data[PressureCut] == 0 && legacy2.data[PitchSource] == 1);
    doc.getDynamicObject()->setProperty("version", 1);
    for (int i = PitchDepth; i < Count; i++)
        doc["values"].getDynamicObject()->removeProperty(idFor(i));
    auto earlier = folder.getChildFile("legacy-test.json");
    CHECK(earlier.replaceWithText(JSON::toString(doc, false, 16)));
    SoundEntry priorSound;
    CHECK(bank.read(earlier, priorSound) && priorSound.data[PitchDepth] == 0 && priorSound.data[PitchSource] == 0);
    MemoryBlock savedProject;
    synth.getStateInformation(savedProject);
    ed.use(9);
    ed.undo.onClick();
    CHECK(synth.identity().first == "Warm Test");
    ed.use(1);
    bank.loadFile(file);
    CHECK(synth.identity().first == "Warm Test");
    CHECK(std::abs(ed.value(PitchDepth) + 3.75f) < .001f && ed.value(PitchSource) == 1);
    CHECK(ed.value(PressureCut) == 2 && ed.value(WheelVib) == .5f);
    CHECK(std::abs(ed.value(WheelPitch) - 7.f) < .001f);
    CHECK(std::abs(ed.value(MixCut) - 2.f) < .001f && ed.value(CutRoute) == 2 && ed.value(MonoTrigger) == 1);
    CHECK(ed.value(PhaserSync) == 8 && ed.value(Wave3) == 5 && std::abs(ed.value(Detail2) - .67f) < .001f);
    CHECK(ed.value(ChorusModel) == 2 && std::abs(ed.value(ChorusTone) - .33f) < .001f);
    CHECK(std::abs(ed.value(AuxSustain) - .27f) < 1.e-5 && std::abs(ed.value(ThirdDirect + 4) - 2) < 1.e-5);
    ed.change(Cut, 1337);
    bank.save.onClick();
    CHECK(bank.confirm == file);
    SoundEntry previous;
    CHECK(bank.read(file, previous) && previous.data[Cut] == saved[Cut]);
    bank.save.onClick();
    CHECK(bank.read(file, previous) && std::abs(previous.data[Cut] - 1337) < .1);
    {
        Instrument fresh;
        Editor reopened(fresh, folder);
        reopened.browser.loadEntry(presetCount);
        CHECK(fresh.identity().first == "Warm Test" && std::abs(reopened.value(Cut) - 1337) < .1);
        auto damaged = folder.getChildFile("invalid.ember");
        damaged.replaceWithText("{broken");
        reopened.browser.loadFile(damaged);
        CHECK(std::abs(reopened.value(Cut) - 1337) < .1);
        CHECK(file.deleteFile());
        fresh.setStateInformation(savedProject.getData(), int(savedProject.getSize()));
        CHECK(fresh.identity().second == "Keys" && fresh.identity().first == "Warm Test");
        for (int i = 0; i < Count; i++)
            CHECK(std::abs(reopened.value(i) - saved[i]) < .002f);
    }
    CHECK(folder.deleteRecursively());
    fprintf(stderr, "Preset search, save, overwrite, file recall, invalid file and project recall passed.\n");
    ed.use(14);
    MemoryBlock space;
    synth.getStateInformation(space);
    ed.use(9);
    synth.setStateInformation(space.getData(), int(space.getSize()));
    CHECK(ed.value(BusModel) == 3 && ed.value(HPMode) == 4 && ed.value(VerbEngine) == 1 &&
          ed.value(EchoEngine) == 1);
    auto prior = AudioProcessor::getXmlFromBinary(space.getData(), int(space.getSize()));
    auto v7state = ValueTree::fromXml(*prior);
    for (int i = AuxSustain; i < Count; ++i)
        v7state.removeChild(v7state.getChildWithProperty("id", idFor(i)), nullptr);
    v7state.getChildWithProperty("id", idFor(PitchEnv)).setProperty("value", -14.f, nullptr);
    MemoryBlock v7bytes;
    AudioProcessor::copyXmlToBinary(*v7state.createXml(), v7bytes);
    synth.setStateInformation(v7bytes.getData(), int(v7bytes.getSize()));
    ed.timerCallback();
    CHECK(ed.pitchSlot == 2 && ed.value(PitchCRoute) == 5 && ed.value(AuxRelease) == 0);
    CHECK(std::abs(ed.value(PitchEnv) + 14) < .001);
    auto v18 = ValueTree::fromXml(*prior);
    for (int i = PitchDepth; i < Count; i++)
        v18.removeChild(v18.getChildWithProperty("id", idFor(i)), nullptr);
    MemoryBlock older;
    AudioProcessor::copyXmlToBinary(*v18.createXml(), older);
    ed.change(PitchDepth, -8);
    synth.setStateInformation(older.getData(), int(older.getSize()));
    CHECK(ed.value(PitchDepth) == 0);
    auto prevState = ValueTree::fromXml(*prior);
    for (int i = DigitalBank; i < Count; i++)
        prevState.removeChild(prevState.getChildWithProperty("id", idFor(i)), nullptr);
    MemoryBlock legacy;
    AudioProcessor::copyXmlToBinary(*prevState.createXml(), legacy);
    synth.setStateInformation(legacy.getData(), int(legacy.getSize()));
    CHECK(!ed.value(DigitalBank) && !ed.value(HPMode) && !ed.value(VerbEngine) && !ed.value(EchoEngine));
    ed.tabs[5].onClick();
    record();
    ed.use(0);
    ed.tabs[0].onClick();
    for (int i = 0; i < Count; i++) {
        if (!seen[i])
            fprintf(stderr, "Missing %s\n", specs[i].name);
        CHECK(seen[i]);
    }
    ed.use(9);
    ed.controls[MixCut].knob.onDragStart();
    CHECK(ed.enabled(OnL1));
    ed.controls[MixCut].knob.onDragEnd();
    ed.change(CutRoute, 2);
    ed.controls[MixCut].knob.onDragStart();
    CHECK(ed.enabled(OnL2));
    ed.controls[MixCut].knob.onDragEnd();
    ed.change(MixCut, 1.5f);
    ed.change(MixLevel, .22f);
    ed.change(Mode, 1);
    ed.change(Glide, .12f);
    ed.change(GlideMode, 1);
    ed.hideAt = 0;
    ed.timerCallback();
    snap("Play.png");
    ed.use(0);
    ed.controls[Cut].knob.setValue(567, sendNotificationSync);
    CHECK(std::abs(ed.value(Cut) - 567) < .1);
    ed.init.onClick();
    ed.init.onClick();
    snap("Init.png");
    CHECK(ed.value(OnA) && !ed.value(OnB) && !ed.value(OnC) && ed.value(Bypass) && !ed.value(OnArp));
    ed.undo.onClick();
    CHECK(std::abs(ed.value(Cut) - 567) < .1);
    ed.redo.onClick();
    CHECK(ed.value(Bypass) && !ed.value(OnArp));
    for (int i = OnA; i <= OnMaster; i++) {
        auto &btn = ed.controls[i].button;
        bool before = ed.enabled(i);
        btn.onClick();
        CHECK(before != ed.enabled(i));
        btn.onClick();
        CHECK(before == ed.enabled(i));
    }
    ed.undo.onClick();
    CHECK(ed.enabled(OnMaster) != bool(preset(9)[OnMaster]));
    ed.redo.onClick();
    CHECK(ed.enabled(OnMaster) == bool(preset(9)[OnMaster]));
    MemoryBlock b;
    synth.load(3);
    synth.getStateInformation(b);
    synth.load(0);
    synth.setStateInformation(b.getData(), int(b.getSize()));
    CHECK(synth.patch == 3 && ed.value(Arp) == 3);
    auto xml = AudioProcessor::getXmlFromBinary(b.getData(), int(b.getSize()));
    auto tree = ValueTree::fromXml(*xml);
    for (int i = OnA; i < Count; i++)
        tree.removeChild(tree.getChildWithProperty("id", idFor(i)), nullptr);
    MemoryBlock old;
    AudioProcessor::copyXmlToBinary(*tree.createXml(), old);
    ed.init.onClick();
    synth.setStateInformation(old.getData(), int(old.getSize()));
    CHECK(ed.value(EnvTiming) == 0);
    CHECK(ed.enabled(OnB) && ed.enabled(OnArp) && ed.value(Arp) == 3 && ed.value(TuneA) == 0);
    AudioBuffer<float> buf(2, 512);
    MidiBuffer mb;
    mb.addEvent(MidiMessage::noteOn(1, 55, .8f), 0);
    float peak = 0;
    for (int j = 0; j < 100; j++) {
        synth.processBlock(buf, mb);
        peak = std::max(peak, buf.getMagnitude(0, 512));
    }
    CHECK(peak > .001);
    for (int i : {OnA, OnB, OnC, OnSub, OnNoise}) {
        Engine e;
        e.target = preset(9);
        e.target[OnA] = 0;
        e.target[i] = 1;
        e.prepare(48000);
        e.note(60, .8);
        float o[2], max = 0;
        for (int t = 0; t < 5000; t++) {
            e.render(o);
            max = std::max(max, std::abs(o[0]));
        }
        CHECK(max > .001);
        e.target[i] = 0;
        for (int t = 0; t < 20000; t++)
            e.render(o);
        CHECK(std::abs(o[0]) < .0001);
    }
    CHECK(synth.supportsMPE());
    ed.use(9);
    ed.change(MpeZone, 1);
    {
        AudioBuffer<float> buf(2, 512);
        MidiBuffer m;
        m.addEvent(MidiMessage::noteOn(2, 60, .8f), 0);
        m.addEvent(MidiMessage::noteOn(3, 60, .8f), 1);
        m.addEvent(MidiMessage::pitchWheel(2, 10240), 2);
        m.addEvent(MidiMessage::channelPressureChange(3, 127), 3);
        m.addEvent(MidiMessage::controllerEvent(3, 74, 127), 4);
        synth.processBlock(buf, m);
        auto &voices = synth.engine.voices;
        CHECK(voices[0].channel == 2 && voices[1].channel == 3);
        CHECK(voices[0].memberPitch > 10 && voices[1].memberPitch == 0 && voices[0].memberPressure == 0);
        CHECK(voices[1].memberPressure > .85f && voices[1].memberSlide > .85f && voices[0].memberSlide == 0);
        m.clear();
        m.addEvent(MidiMessage::noteOff(2, 60), 0);
        synth.processBlock(buf, m);
        CHECK(!voices[0].on && voices[1].on);
    }
    ed.use(0);
    ed.tabs[0].onClick();
    auto &m = synth.mapping;
    ed.mapKey.onClick();
    CHECK(ed.learn.isVisible() && ed.learn.targetAt(ed.controls[Cut].knob.getBounds().getCentre()) == Cut);
    auto sendCC = [&](int ch, int cc, int v) {
        AudioBuffer<float> buf(2, 128);
        MidiBuffer events;
        events.addEvent(MidiMessage::controllerEvent(ch, cc, v), 3);
        synth.processBlock(buf, events);
        ed.pollLearn();
        m.timerCallback();
    };
    ed.selectLearn(Cut, false);
    sendCC(1, 1, 64);
    CHECK(m.armed == Cut && synth.engine.wheel > .49f);
    ed.change(MpeZone, 1);
    sendCC(2, 74, 127);
    CHECK(m.armed == Cut && synth.engine.members[2].slide == 1);
    ed.change(MpeZone, 0);
    sendCC(2, 64, 0);
    CHECK(m.armed == Cut);
    sendCC(2, 21, 60);
    CHECK(m.slots[Cut].key == MidiLearn::code(2, 21));
    sendCC(2, 21, 127);
    CHECK(ed.value(Cut) == specs[Cut].hi);
    sendCC(1, 21, 0);
    CHECK(ed.value(Cut) == specs[Cut].hi);
    sendCC(2, 21, 0);
    CHECK(ed.value(Cut) == specs[Cut].lo);
    ed.selectLearn(Res, false);
    sendCC(2, 21, 12);
    CHECK(m.slots[Cut].key == 0);
    ed.undo.onClick();
    CHECK(m.slots[Cut].key == MidiLearn::code(2, 21) && !m.slots[Res].key);
    ed.selectLearn(Res, false);
    sendCC(2, 22, 60);
    ed.selectLearn(Drive, false);
    snap("MidiMap.png");
    ed.mapKey.onClick();
    CHECK(!ed.learn.isVisible() && m.armed < 0);
    MemoryBlock mapped;
    synth.getStateInformation(mapped);
    ed.selectLearn(Cut, true);
    CHECK(!m.slots[Cut].key);
    ed.undo.onClick();
    CHECK(m.slots[Cut].key == MidiLearn::code(2, 21));
    ed.redo.onClick();
    CHECK(!m.slots[Cut].key);
    synth.setStateInformation(mapped.getData(), int(mapped.getSize()));
    ed.checkpoint();
    CHECK(!ed.undo.isEnabled() && m.slots[Cut].key == MidiLearn::code(2, 21));
    ed.use(1);
    CHECK(m.slots[Cut].key == MidiLearn::code(2, 21));
    auto &knob = ed.controls[Cut].knob;
    float beforeCut = ed.value(Cut);
    {
        Slider::ScopedDragNotification drag(knob);
        knob.setValue(888, sendNotificationSync);
        knob.setValue(1234, sendNotificationSync);
    }
    ed.checkpoint();
    CHECK(ed.value(Cut) != beforeCut);
    ed.undo.onClick();
    CHECK(ed.value(Cut) == beforeCut);
    ed.redo.onClick();
    CHECK(std::abs(ed.value(Cut) - 1234) < .1f);
    fprintf(stderr, "Undo, redo, MIDI learn, control changes and mapping recall passed.\n");
    fprintf(stderr, "Verified controls, Init, undo, power, migration, audio. MIDI peak %.4f\n", peak);
}
