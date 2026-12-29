#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "BinaryData.h"
using namespace ember;
using namespace juce;
using State = AudioProcessorValueTreeState;
static String idFor(int i) {
    return "ember" + String(i);
}
static String labelFor(int i) {
    if ((i >= AuxDirect && i <= EndDirect))
        return String(i >= ThirdDirect ? "LFO 3 to " : "Env 3 to ") + specs[i].name;
    if (i >= PitchDepth)
        return specs[i].name;
    return (i == TideTime || i == TideFeedback ? String("Tide ")
            : i >= MoonFirst                   ? String("Moon ")
            : i >= TideFirst                   ? String("Tide ")
            : i >= StackMode                   ? String()
            : i >= KeyMap                      ? String("Key to ")
            : i >= VelocityMap                 ? String("Velocity to ")
            : i >= Direct && i < OnA           ? "Bus " + String((i - Direct) / 8 + 1) + " "
            : i >= Matrix && i < Fx            ? "Route " + String((i - Matrix) / 3 + 1) + " "
                                               : String()) +
           specs[i].name;
}
static bool steppedDial(int i) {
    return i == DSync || (i >= ChorusSync && i <= MoonModSync) || i == Arp || i == Rate || i == Clock1 ||
           i == Clock2 || i == Clock3;
}
static String formatted(int i, float v) {
    if (i >= SeqEnable)
        return String(roundToInt(v));
    if (steppedDial(i))
        return StringArray::fromTokens(specs[i].options, "|", "")[roundToInt(v)];
    if ((i >= AuxDirect && i <= EndDirect))
        return formatted(Direct + (i - AuxDirect) % 8, v);
    if (i == Rate3 || i == WowRate)
        return String(v, 2) + " Hz";
    if (i == Phase3)
        return String(v * 360, 0) + " deg";
    if (i == Fade3)
        return formatted(Delay1, v);
    if (i == AuxRelease && v == 0)
        return "AD";
    if (i == PitchEnv)
        return String(v, 2) + " st";
    if (i == AuxRelease || i == PitchAttack || i == PitchDecay)
        return String(v, v < 10 ? 1 : 0) + " ms";
    if (i == PitchCurve)
        return std::abs(v) < .005f ? "Linear" : String(v * 100, 0) + "%";
    if (i == DirtHP)
        return v < .01f ? "Off" : String(v, 1) + " Hz";
    if (i == DirtTrim)
        return String(v, 1) + " dB";
    if (i == CrushBits)
        return String(roundToInt(v)) + " bit";
    if (i == CrushHold)
        return "1 / " + String(roundToInt(v));
    if (i > DirtModel)
        return String(v * 100, 1) + "%";
    if (i == CrossL)
        return String(roundToInt((1 - v) * 100)) + " / " + String(roundToInt(v * 100));
    if (i == MixCut)
        return String(v, 2) + " oct";
    if (i >= MixLevel && i <= MixPan)
        return String(v * 100, 1) + "%";
    if (i >= VelocityPitch)
        return (v >= .005f ? String("+") : String()) + String(std::abs(v) < .005f ? 0.f : v, 2) + " st";
    if (i == PitchDepth)
        return String(v, 2) + " st";
    if (i == Noise)
        return String(v * 100, 2) + "%";
    if (i == TideTime || i == MoonPre)
        return String(v, 1) + " ms";
    if (i == TideFeedback)
        return String(v, 1) + "%";
    if (i == MoonDamp)
        return String(v, 0) + " Hz";
    if (i >= TideFirst && i < PitchDepth)
        return String(v, std::abs(v) < 10 ? 2 : 1) + spaceUnits[i - TideFirst];
    if (i == HPEnv)
        return String(v, 2) + " oct";
    if (i == HPCut)
        return String(v, 0) + " Hz";
    if (i >= A && i <= FR) {
        if (i == S || i == FS)
            return String(v * 100, 1) + "%";
        return v < 1 ? String(v * 1000, 1) + " ms" : String(v, 3) + " s";
    }
    if (i == PairTune)
        return String(v, 1) + " ct";
    if (i == LagTime)
        return String(v * 1000, 1) + " ms";
    if (i == SquareDepth || i == AddDepth)
        return String(v, 2) + " oct";
    if (i >= VelocityMap && i < StackMode)
        return (v >= .0005f ? String("+") : String()) + String(std::abs(v) < .0005f ? 0.f : v * 100, 1) + "%";
    if (i == LSteps1 || i == LSteps2)
        return String(v, 0);
    if (i == LPhase1 || i == LPhase2)
        return String(v * 360, 0) + " deg";
    if (i == LSlew1 || i == LSlew2)
        return String(v * 1000, 0) + " ms";
    if (i >= Direct && i < OnA) {
        int k = (i - Direct) % 8;
        if (k < 3)
            return String(v, 2) + " st";
        if (k == 4)
            return String(v, 2) + " oct";
    }
    if (i == FineA || i == FineC)
        return String(v, 1) + " ct";
    if (i == Trim)
        return String(v, 1) + " dB";
    if (i == TuneA || i == TuneC)
        return String(v, 0) + " st";
    if (i == Delay1 || i == Delay2)
        return String(v, 2) + " s";
    if (i == Cut || i == Center || i == Tone || i == HP || i == LP || i == L1 || i == L2 || i == Speed ||
        i == Spin)
        return v >= 1000 ? String(v / 1000, 2) + " kHz" : String(v, v < 30 ? 2 : 0) + " Hz";
    if (i == ember::Time || i == Pre || i == Age || i == Glide)
        return v < 1 ? String(v * 1000, 0) + " ms" : String(v, 2) + " s";
    if (i == Gain || i == Low || i == Mid || i == High || i == Thresh || i == Make)
        return String(v, 1) + " dB";
    if (i == Tune || i == Bend)
        return String(v, 0) + " st";
    if (i == Fine)
        return String(v, 1) + " ct";
    if (i == Env || i == PVel || i == PressureCut || i == WheelCut)
        return String(v, 2) + " oct";
    if (i == Comp)
        return String(v, 1) + " : 1";
    if (i == RatioA || i == RatioB)
        return String(32 >> jlimit(0, 4, roundToInt(v) + 2)) + " ft";
    if (i == Tempo || i == Oct)
        return String(v, 0);
    return String(v * 100, 0) + "%";
}
// The host and preset use stable choice IDs. The panel uses time-ordered detents.
// Free timing is selected by the Sync key, outside the musical range of the dial.
struct DivisionDial : private Slider::Listener {
    int id;
    Slider &dial;
    std::vector<int> order;
    ParameterAttachment binding;
    bool dragging = false;

    DivisionDial(int param, Slider &slider, RangedAudioParameter &parameter)
        : id(param), dial(slider),
          binding(parameter, [this](float v) { dial.setValue(position(roundToInt(v)), dontSendNotification); }) {
        order = makeOrder(id);
        dial.setRange(0, int(order.size()) - 1, 1);
        dial.textFromValueFunction = [this](double v) { return formatted(id, choice(v)); };
        dial.setMouseDragSensitivity(230);
        dial.addListener(this);
        binding.sendInitialUpdate();
        dial.updateText();
    }
    static std::vector<int> makeOrder(int id) {
        std::vector<int> order;
        const bool duration = id == DSync || id == EchoSync || id == PreSync;
        auto beats = id == Rate ? arpBeats : duration ? timeBeats : cycleBeats;
        for (int k = id == Rate ? 0 : 1; k <= int(specs[id].hi); ++k)
            order.push_back(k);
        std::sort(order.begin(), order.end(),
                  [&](int a, int b) { return duration ? beats[a] < beats[b] : beats[a] > beats[b]; });
        return order;
    }
    ~DivisionDial() override { dial.removeListener(this); }
    int position(int code) const {
        auto found = std::find(order.begin(), order.end(), code);
        return found == order.end() ? 0 : int(found - order.begin());
    }
    int choice(double pos) const { return order[size_t(jlimit(0, int(order.size()) - 1, roundToInt(pos)))]; }
    void sliderDragStarted(Slider *) override {
        dragging = true;
        binding.beginGesture();
    }
    void sliderValueChanged(Slider *) override {
        float v = float(choice(dial.getValue()));
        if (dragging)
            binding.setValueAsPartOfGesture(v);
        else
            binding.setValueAsCompleteGesture(v);
    }
    void sliderDragEnded(Slider *) override {
        binding.endGesture();
        dragging = false;
    }
};

static State::ParameterLayout layout() {
    State::ParameterLayout l;
    const auto defaults = preset(0);
    for (int i = 0; i < Count; i++) {
        auto s = specs[i];
        ParameterID id(idFor(i), i >= MpeZone         ? 13
                                 : i >= ChorusModel   ? 12
                                 : i >= AuxSustain    ? 11
                                 : i >= PitchEnv      ? 10
                                 : i >= DirtModel     ? 9
                                 : i >= MixPitch      ? 8
                                 : i >= VelocityPitch ? 7
                                 : i >= PressureCut   ? 6
                                 : i >= PitchDepth    ? 5
                                 : i >= DigitalBank   ? 4
                                 : i == EnvTiming     ? 3
                                 : i >= StackMode     ? 2
                                                      : 1);
        if (s.options)
            l.add(std::make_unique<AudioParameterChoice>(
                id, labelFor(i), StringArray::fromTokens(s.options, "|", ""), int(defaults[i])));
        else {
            NormalisableRange<float> r(s.lo, s.hi, integerControl(i) ? 1.f : 0.f);
            if (s.log)
                r = NormalisableRange<float>(
                    s.lo, s.hi, [](float a, float b, float x) { return a * std::pow(b / a, x); },
                    [](float a, float b, float x) { return std::log(x / a) / std::log(b / a); });
            if (i == AuxRelease || i == PitchAttack || i == DirtHP || i == Glide || i == Speed || i == Spin)
                r.skew = .45f;
            if ((i >= VelocityPitch && i <= MixPitch) || i == PitchDepth || i == PitchEnv ||
                ((i >= AuxDirect && i <= EndDirect) && (i - AuxDirect) % 8 < 3) ||
                (i >= Direct && i < OnA && (i - Direct) % 8 < 3)) {
                r.skew = .44f;
                r.symmetricSkew = true;
            }
            auto attr = AudioParameterFloatAttributes().withStringFromValueFunction(
                [i](float v, int) { return formatted(i, v); });
            if (i >= A && i <= FR)
                attr = attr.withValueFromStringFunction([i](const String &str) {
                    auto t = str.trim().toLowerCase();
                    float v = t.getFloatValue();
                    if (i == S || i == FS)
                        return t.containsChar('%') || v > 1 ? v * .01f : v;
                    return t.endsWith("ms") ? v * .001f : v;
                });
            l.add(std::make_unique<AudioParameterFloat>(id, labelFor(i), r, defaults[i], attr));
        }
    }
    return l;
}
static Font digits(float height);
#include "HiFi.h"
#include "MidiLearn.h"
struct Instrument : AudioProcessor {
    OutputPeaks outputPeaks;
    LfoHistory lfoHistory;
    State state{*this, nullptr, "Ember", layout()};
    Engine engine;
    MidiLearn mapping;
    std::atomic<unsigned> restoredState{0};
    MidiKeyboardState keys;
    std::atomic<int> laneStep[2]{{-1}, {-1}};
    std::atomic<int> playStep{-1};
    std::atomic<int> lastVelocity{0}, lastPressure{0}, lastWheel{0};
    // GUI performance gestures are transient. The audio thread owns engine state.
    static constexpr float idleWheel = -2.f;
    std::atomic<float> pendingBend{idleWheel}, pendingMod{idleWheel}, lastBend{0};
    std::atomic<float> *values[Count];
    std::atomic<int> patch{0};
    std::atomic<unsigned> generation{1};
    CriticalSection metadata;
    String userName, userCategory;
    void identify(int n, String name = {}, String category = {}) {
        ScopedLock guard(metadata);
        userName = name;
        userCategory = category;
        patch = n;
        ++generation;
    }
    std::pair<String, String> identity() {
        ScopedLock guard(metadata);
        return patch < 0 ? std::make_pair(userName, userCategory)
                         : std::make_pair(String(names[patch.load()]), String());
    }
    std::atomic<bool> resetNotes{false};
    Instrument() : AudioProcessor(BusesProperties().withOutput("Stereo", AudioChannelSet::stereo(), true)) {
        for (int i = 0; i < Count; i++)
            values[i] = state.getRawParameterValue(idFor(i));
        mapping.init(state);
    }
    void load(int n) { applyPatch(n, preset(n)); }
    void applyPatch(int n, const Patch &data, String name = {}, String category = {}) {
        mapping.clearPending();
        for (int i = 0; i < Count; i++) {
            auto *param = state.getParameter(idFor(i));
            param->beginChangeGesture();
            param->setValueNotifyingHost(param->convertTo0to1(data[i]));
            param->endChangeGesture();
        }
        identify(n, name, category);
        resetNotes = true;
    }
    const String getName() const override { return "Ember"; }
    bool supportsMPE() const override { return true; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 60; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const String getProgramName(int) override { return {}; }
    void changeProgramName(int, const String &) override {}
    bool isBusesLayoutSupported(const BusesLayout &b) const override {
        return b.getMainOutputChannelSet() == AudioChannelSet::stereo();
    }
    void capture() {
        for (int i = 0; i < Count; i++) {
            auto &slot = mapping.slots[i];
            int pending = slot.pending.load();
            engine.target[i] = pending < 0 ? values[i]->load() : MidiLearn::raw(slot, pending);
        }
    }
    void prepareToPlay(double sr, int) override {
        capture();
        engine.prepare(float(sr));
        outputPeaks.read(0);
        outputPeaks.read(1);
        keys.reset();
        lastVelocity = lastPressure = lastWheel = 0;
        lastBend = 0;
        pendingBend = pendingMod = idleWheel;
    }
    void releaseResources() override {}
    void reset() override { resetNotes = true; }
    void processBlock(AudioBuffer<float> &audio, MidiBuffer &midi) override {
        ScopedNoDenormals guard;
        int n = audio.getNumSamples();
        audio.clear();
        if (!n || audio.getNumChannels() < 2)
            return;
        keys.processNextMidiBuffer(midi, 0, n, true);
        capture();
        if (resetNotes.exchange(false)) {
            engine.panic();
            engine.syncPatch();
        }
        if (auto bend = pendingBend.exchange(idleWheel); bend != idleWheel)
            engine.bend = bend;
        if (auto mod = pendingMod.exchange(idleWheel); mod != idleWheel)
            engine.wheel = mod;
        engine.host = 0;
        if (auto *play = getPlayHead())
            if (auto pos = play->getPosition()) {
                if (auto bpm = pos->getBpm())
                    engine.host = float(*bpm);
                if (engine.target[Sync] && pos->getIsPlaying())
                    if (auto ppq = pos->getPpqPosition())
                        engine.fx.hostPosition(*ppq, engine.target);
            }
        engine.update();
        auto it = midi.begin();
        float peakL = 0, peakR = 0;
        auto *l = audio.getWritePointer(0);
        auto *r = audio.getWritePointer(1);
        for (int j = 0; j < n; j++) {
            while (it != midi.end() && (*it).samplePosition <= j) {
                auto m = (*it).getMessage();
                ++it;
                int channel = m.getChannel();
                auto *member = engine.isMember(channel) ? &engine.members[channel] : nullptr;
                if (m.isController())
                    mapping.controller(channel, m.getControllerNumber(), m.getControllerValue(), engine);
                if (m.isNoteOn())
                    lastVelocity = m.getVelocity();
                if (m.isNoteOnOrOff())
                    engine.note(m.getNoteNumber(), m.getFloatVelocity() * (m.isNoteOn() ? 1 : 0), channel);
                else if (m.isAllNotesOff() || m.isAllSoundOff())
                    engine.panic();
                else if (member && m.isPitchWheel())
                    member->bend = (m.getPitchWheelValue() - 8192) / 8192.f;
                else if (member && m.isChannelPressure())
                    member->pressure = m.getChannelPressureValue() / 127.f;
                else if (member && m.isControllerOfType(74))
                    member->slide = (m.getControllerValue() - 64) / (m.getControllerValue() < 64 ? 64.f : 63.f);
                else if (m.isPitchWheel())
                    engine.bend = (m.getPitchWheelValue() - 8192) / 8192.f;
                else if (m.isChannelPressure())
                    engine.pressure = m.getChannelPressureValue() / 127.f;
                else if (m.isControllerOfType(1))
                    engine.wheel = m.getControllerValue() / 127.f;
                else if (m.isControllerOfType(64))
                    engine.sustain(m.getControllerValue() >= 64);
            }
            float pair[2];
            engine.render(pair);
            lfoHistory.capture(engine);
            l[j] = pair[0];
            r[j] = pair[1];
            peakL = std::max(peakL, std::abs(pair[0]));
            peakR = std::max(peakR, std::abs(pair[1]));
        }
        outputPeaks.push(0, peakL);
        outputPeaks.push(1, peakR);
        playStep = engine.seq.cursor;
        for (int k = 0; k < 2; k++)
            laneStep[k] = engine.seq.position[k];
        lastBend = engine.bend;
        float meterPressure = engine.pressure;
        if (engine.zone)
            for (const auto &v : engine.voices)
                if (v.on)
                    meterPressure = std::max(meterPressure, v.memberPressure);
        lastPressure = roundToInt(meterPressure * 127);
        lastWheel = roundToInt(engine.wheel * 127);
        midi.clear();
    }
    void getStateInformation(MemoryBlock &b) override {
        auto tree = state.copyState();
        tree.setProperty("midiLearn", mapping.save(), nullptr);
        {
            ScopedLock guard(metadata);
            tree.setProperty("preset", patch.load(), nullptr);
            tree.setProperty("soundName", userName, nullptr);
            tree.setProperty("soundCategory", userCategory, nullptr);
        }
        if (auto xml = tree.createXml())
            copyXmlToBinary(*xml, b);
    }
    void setStateInformation(const void *d, int n) override {
        if (auto xml = getXmlFromBinary(d, n))
            if (xml->hasTagName("Ember")) {
                auto tree = ValueTree::fromXml(*xml);
                const bool oldContour = tree.getChildWithProperty("id", idFor(PitchEnv)).isValid() &&
                                        !tree.getChildWithProperty("id", idFor(AuxSustain)).isValid();
                int restored = jlimit(-1, presetCount - 1, int(tree.getProperty("preset", 0)));
                if (!tree.getChildWithProperty("id", idFor(OnA)).isValid()) {
                    for (int i = OnA; i < Count; i++) {
                        ValueTree node("PARAM");
                        node.setProperty("id", idFor(i), nullptr);
                        node.setProperty("value", specs[i].init, nullptr);
                        tree.addChild(node, -1, nullptr);
                    }
                }
                if (!tree.getChildWithProperty("id", idFor(Bank)).isValid()) {
                    for (int i = Bank; i < Count; i++) {
                        ValueTree node("PARAM");
                        node.setProperty("id", idFor(i), nullptr);
                        node.setProperty("value", specs[i].init, nullptr);
                        tree.addChild(node, -1, nullptr);
                    }
                }
                if (!tree.getChildWithProperty("id", idFor(VelocityMap)).isValid()) {
                    for (int i = VelocityMap; i < StackMode; i++) {
                        ValueTree node("PARAM");
                        node.setProperty("id", idFor(i), nullptr);
                        node.setProperty("value", 0.f, nullptr);
                        tree.addChild(node, -1, nullptr);
                    }
                }
                if (!tree.getChildWithProperty("id", idFor(StackMode)).isValid()) {
                    for (int i = StackMode; i < Count; i++) {
                        ValueTree node("PARAM");
                        node.setProperty("id", idFor(i), nullptr);
                        node.setProperty("value", specs[i].init, nullptr);
                        tree.addChild(node, -1, nullptr);
                    }
                }
                if (!tree.getChildWithProperty("id", idFor(EnvTiming)).isValid()) {
                    ValueTree node("PARAM");
                    node.setProperty("id", idFor(EnvTiming), nullptr);
                    node.setProperty("value", 0.f, nullptr);
                    tree.addChild(node, -1, nullptr);
                }
                if (!tree.getChildWithProperty("id", idFor(DigitalBank)).isValid()) {
                    for (int i = DigitalBank; i < Count; i++) {
                        ValueTree node("PARAM");
                        node.setProperty("id", idFor(i), nullptr);
                        node.setProperty("value", specs[i].init, nullptr);
                        tree.addChild(node, -1, nullptr);
                    }
                }
                for (int i = PitchDepth; i < Count; i++)
                    if (!tree.getChildWithProperty("id", idFor(i)).isValid()) {
                        ValueTree node("PARAM");
                        node.setProperty("id", idFor(i), nullptr);
                        node.setProperty("value", specs[i].init, nullptr);
                        tree.addChild(node, -1, nullptr);
                    }
                if (oldContour) {
                    tree.getChildWithProperty("id", idFor(PitchCRoute)).setProperty("value", 5.f, nullptr);
                    tree.getChildWithProperty("id", idFor(AuxRelease)).setProperty("value", 0.f, nullptr);
                }
                mapping.restore(tree.getProperty("midiLearn").toString());
                state.replaceState(tree);
                ++restoredState;
                identify(restored, tree.getProperty("soundName", "User sound").toString(),
                         tree.getProperty("soundCategory", "Other").toString());
                resetNotes = true;
            }
    }
    bool hasEditor() const override { return true; }
    AudioProcessorEditor *createEditor() override;
};
static const Colour ink(0xff111112), panel(0xff262527), cream(0xffeeeae0), copper(0xffffb455), sage(0xffe1ab65);
#include "Hardware.h"
struct Skin : Hardware {
    Skin(int model = 0) : Hardware(model) {
        setColour(ComboBox::backgroundColourId, ink);
        setColour(ComboBox::textColourId, cream);
        setColour(ComboBox::outlineColourId, Colour(0xff505254));
        setColour(ComboBox::arrowColourId, copper);
        setColour(PopupMenu::backgroundColourId, ink);
        setColour(PopupMenu::textColourId, cream);
        setColour(PopupMenu::highlightedBackgroundColourId, copper);
        setColour(PopupMenu::highlightedTextColourId, ink);
        setColour(TextButton::buttonColourId, panel);
        setColour(TextButton::textColourOffId, cream);
        setColour(TextButton::buttonOnColourId, copper);
        setColour(TextButton::textColourOnId, ink);
        setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
        setColour(Slider::textBoxTextColourId, Colour(0xffc9c4ba));
    }

    void drawButtonBackground(Graphics &g, Button &b, const Colour &, bool hover, bool down) override {
        auto r = b.getLocalBounds().toFloat().reduced(1);
        if (b.getProperties().contains("route"))
            return;
        bool on = b.getToggleState();
        const bool selector = b.getProperties().contains("selector");
        const bool indicator = selector || b.getProperties().contains("rocker");
        if (indicator || b.getProperties().contains("deck")) {
            g.setColour(Colour(0xff080a0b));
            g.fillRect(b.getLocalBounds());
            auto top = down ? 0xff303334 : hover ? 0xff77797b : 0xff66686a;
            g.setGradientFill(ColourGradient(Colour(top), 0, 1, Colour(0xff242629), 0, r.getBottom(), false));
            g.fillRect(r);
            g.setColour(Colours::white.withAlpha(down ? .12f : .4f));
            g.drawHorizontalLine(2, 2, r.getRight() - 1);
            if (indicator) {
                g.setColour(on ? (selector ? copper : phosphor) : Colour(0xff16191b));
                g.fillRect(b.getWidth() / 2 - 9, 4, 18, 2);
            }
            return;
        }
        g.setColour(Colour(0xff090909));
        g.fillRect(b.getLocalBounds());
        r = r.reduced(0, 1);
        g.setGradientFill(ColourGradient(Colour(down || on ? 0xff1d1d1e
                                                : hover    ? 0xff514e48
                                                           : 0xff393838),
                                         0, 1, Colour(0xff222123), 0, r.getBottom(), false));
        g.fillRect(r);
        g.setColour(Colour(on || down ? 0xff101011 : 0xff686563));
        g.drawHorizontalLine(2, 1, r.getRight());
    }
    void drawButtonText(Graphics &g, TextButton &b, bool hover, bool down) override {
        bool key = b.getProperties().contains("selector"), rocker = b.getProperties().contains("rocker");
        auto area = b.getLocalBounds();
        if (b.getProperties().contains("route")) {
            g.setFont(silk(12));
            g.setColour(hover ? cream : copper);
            g.drawFittedText(b.getButtonText() + "  ›", area, Justification::centredLeft, 1);
            return;
        }
        if (b.getProperties().contains("wave")) {
            int wave = int(b.getProperties()["wave"]);
            Path symbol;
            float cx = area.getCentreX(), cy = area.getCentreY() + 2;
            if (wave == 4) {
                symbol.startNewSubPath(cx - 8, cy + 2);
                for (int k = 0; k < 4; ++k) {
                    float x = cx - 8 + 4 * k;
                    symbol.lineTo(x, cy + (k == 0 ? 2 : k == 1 ? -4 : k == 2 ? 4 : -1));
                    symbol.lineTo(x + 4, symbol.getCurrentPosition().y);
                }
            } else {
                for (int k = 0; k <= 48; ++k) {
                    float phase = k / 48.f;
                    float y = cy - 4.5f * modulationWave(wave, phase, 0);
                    if (k)
                        symbol.lineTo(cx - 8 + 16 * phase, y);
                    else
                        symbol.startNewSubPath(cx - 8, y);
                }
            }
            g.setColour(b.getToggleState() ? phosphor : cream);
            g.strokePath(symbol, PathStrokeType(1.25f));
            return;
        }
        if (key || rocker || b.getProperties().contains("deck")) {
            g.setFont(key ? silk(10.4f, .055f) : silk(10.2f, .025f));
            g.setColour(!b.isEnabled() ? cream.withAlpha(.48f) : key && b.getToggleState() ? copper : cream);
            g.drawFittedText(b.getButtonText().toUpperCase(), area.translated(0, key || rocker ? 2 : 0),
                             Justification::centred, 1);
            return;
        }
        if (b.getToggleState() && b.getProperties().contains("dirtKey")) {
            g.setColour(copper);
            g.fillRect(area.getCentreX() - 17, 3, 34, 2);
        }
        g.setColour(b.getToggleState() || hover ? cream : Colour(0xffccc4b9));
        g.setFont(silk(10.8f, .05f));
        auto str = b.getButtonText();
        if (str == "<" || str == ">") {
            float x = area.getCentreX(), y = area.getCentreY(), d = str == "<" ? -4 : 4;
            Path p;
            p.addTriangle(x + d, y, x - d, y - 5, x - d, y + 5);
            g.fillPath(p);
        } else
            g.drawFittedText(str.toUpperCase(), area, Justification::centred, 1);
    }
    Font getTextButtonFont(TextButton &, int h) override {
        return Font(FontOptions(h < 29 ? 13.f : 14.5f, Font::bold));
    }
};
#include "Presets.h"
struct PerformanceWheel : Component {
    const bool spring;
    std::atomic<float> &pending;
    float position = 0, origin = 0;
    bool held = false;
    PerformanceWheel(bool pitch, std::atomic<float> &target) : spring(pitch), pending(target) {
        setName(pitch ? "Pitch bend" : "Mod wheel");
        setMouseCursor(MouseCursor::UpDownResizeCursor);
    }
    void follow(float v) {
        if (!held && position != v) {
            position = v;
            repaint();
        }
    }
    void send(float v) {
        pending = position = jlimit(spring ? -1.f : 0.f, 1.f, v);
        repaint();
    }
    void mouseDown(const MouseEvent &) override {
        held = true;
        origin = position;
    }
    void mouseDrag(const MouseEvent &e) override {
        send(origin - e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 240.f : 56.f));
    }
    void release() {
        if (held && spring)
            send(0);
        held = false;
    }
    void mouseUp(const MouseEvent &) override { release(); }
    void mouseDoubleClick(const MouseEvent &) override {
        origin = 0;
        send(0);
    }
    void visibilityChanged() override {
        if (!isShowing())
            release();
    }
    void paint(Graphics &g) override {
        int cx = getWidth() / 2;
        g.setColour(cream);
        g.setFont(silk(11.5f));
        g.drawText(spring ? "BEND" : "MOD", 0, 0, getWidth(), 15, Justification::centred);
        g.setColour(Colour(0xff66625c));
        g.fillRoundedRectangle(cx - 15, 16, 30, 59, 4);
        g.setColour(Colour(0xff080809));
        g.fillRoundedRectangle(cx - 15, 15, 30, 59, 4);
        for (int y : {23, 44, 65}) {
            g.setColour(y == 44 && spring ? copper : cream.withAlpha(.6f));
            g.drawHorizontalLine(y, cx - 20, cx - 16);
            g.drawHorizontalLine(y, cx + 16, cx + 20);
        }
        float y = 44 - (spring ? position : 2 * position - 1) * 21;
        ColourGradient body(Colour(0xff151415), 0, 17, Colour(0xff0e0d0e), 0, 72, false);
        body.addColour(.37, Colour(0xff585652));
        body.addColour(.7, Colour(0xff343334));
        g.setGradientFill(body);
        g.fillRoundedRectangle(cx - 11, 17, 22, 55, 3);
        for (float k = 19 + std::fmod(y, 4.f); k < 71; k += 4) {
            g.setColour(Colour(0x99000000));
            g.drawHorizontalLine(int(k), cx - 10, cx + 10);
            g.setColour(Colour(0x30ffffff));
            g.drawHorizontalLine(int(k) + 1, cx - 10, cx + 10);
        }
        g.setColour(Colours::black);
        g.fillRoundedRectangle(cx - 12, y - 4, 24, 10, 2);
        g.setColour(Colour(0xff514e48));
        g.fillRoundedRectangle(cx - 12, y - 4, 24, 7, 2);
        g.setColour(copper);
        g.fillRect(float(cx - 11), y - 1, 22.f, 2.f);
    }
};
#include "Sequencer.h"
#include "LearnPanel.h"
#include "EditHistory.h"
struct Editor : AudioProcessorEditor, private Timer {
    Instrument &synth;
    EditHistory history{synth};
    LearnPanel learn{synth.mapping};
    Label midiStatus;
    TextButton redo{"Redo"}, mapKey{"MIDI Map"};
    StepPanel grid{synth};
    StereoDisplay stereo{synth.outputPeaks};
    ScopeFeed scopeFeed{synth.lfoHistory, synth.values};
    LfoDisplay lfoDisplay{scopeFeed};
    LfoDisplay scopes[4]{{scopeFeed, 0}, {scopeFeed, 1}, {scopeFeed, 2}, {scopeFeed, 3}};
    int pitchSlot = 0;
    bool extraPitch = false, chaos3 = false;
    struct BeatKey : TextButton {
        int lastDivision = 0;
        bool synced = false;
    };
    static constexpr int clocks[] = {Clock1,
                                     Clock2,
                                     Clock3,
                                     ChorusSync,
                                     PhaserSync,
                                     DSync,
                                     EchoSync,
                                     PreSync,
                                     WowSync,
                                     TideModSync,
                                     MoonModSync,
                                     TideEchoIIIds[12],
                                     MoonHallIIIds[12],
                                     TideEchoIIIds[14],
                                     MoonHallIIIds[14],
                                     TideEchoIIIds[15],
                                     MoonHallIIIds[15]};
    std::array<BeatKey, std::size(clocks)> beatKeys;
    BeatKey &beatKey(int id) {
        auto it = std::find(std::begin(clocks), std::end(clocks), id);
        jassert(it != std::end(clocks));
        return beatKeys[size_t(it - std::begin(clocks))];
    }
    void syncButton(int id, String label, int x, int y, int width) {
        auto &key = beatKey(id);
        key.setButtonText(label.toUpperCase());
        int w = std::min(width - 2, 82);
        key.setBounds(x + (width - w) / 2, y, w, 20);
        key.setToggleState(value(id) != 0, dontSendNotification);
        key.setVisible(true);
    }
    void timed(int param, int clock, String label, int x, int y, int w, int h, int gate = -1) {
        syncButton(clock, label, x, y, w);
        put(value(clock) ? clock : param, x, y + 20, w, h - 20, "-", gate);
    }
    bool timingChanged() const {
        for (size_t i = 0; i < beatKeys.size(); ++i)
            if (beatKeys[i].synced != bool(value(clocks[i])))
                return true;
        return false;
    }
    Image metal = ImageCache::getFromMemory(BinaryData::Metal_png, BinaryData::Metal_pngSize);
    String programCaption;
    PerformanceWheel pitchWheel{true, synth.pendingBend}, modWheel{false, synth.pendingMod};
    Skin skin, blue{1}, walnut{2}, orange{3}, neutral{4};
    Skin *skins[5] = {&skin, &blue, &walnut, &orange, &neutral};
    int circuit = -1;
    MidiKeyboardComponent keyboard;
    ComboBox menu, spaceSelect, program;
    PresetBrowser browser;
    unsigned shownGeneration = 0;

    void updateIdentity() {
        shownGeneration = synth.generation.load();
        pitchSlot = value(PitchEnv) ? 2 : value(PitchDepth) ? 1 : 0;
        resized();
        auto info = synth.identity();
        int i = browser.currentIndex();
        menu.setTextWhenNothingSelected(info.first);
        menu.setSelectedId(i + 1, dontSendNotification);
        if (i >= 0)
            info.second = browser.library[i].category;
        programCaption =
            (i < 0 ? String("USER") : String(i + 1).paddedLeft('0', 3)) + "   /   " + info.second.toUpperCase();
        repaint(172, 7, 240, 58);
        browser.updateFields(info.first, info.second);
        browser.selectCurrent();
        browser.repaint();
    }
    void fillMenu() {
        menu.clear(dontSendNotification);
        for (int i = 0; i < int(browser.library.size()); i++) {
            if (i == presetCount)
                menu.addSectionHeading("User presets");
            auto &item = browser.library[i];
            menu.addItem(item.factory < 0 ? item.name + "  /  " + item.category : item.name, i + 1);
        }
        int index = browser.currentIndex();
        menu.setSelectedId(index + 1, dontSendNotification);
    }
    void stepPreset(int direction) {
        if (page == 10) {
            int count = int(browser.rows.size());
            if (count == 0)
                return;
            int selected = browser.list.getSelectedRow();
            browser.loadRow(selected < 0 ? (direction > 0 ? 0 : count - 1)
                                         : (selected + count + direction) % count);
            return;
        }
        int n = int(browser.library.size()), i = browser.currentIndex();
        browser.loadEntry(i < 0 ? (direction > 0 ? 0 : n - 1) : (i + n + direction) % n);
    }
    int spacePage = 0, shownHP = -1, fxChoice = -1;
    Image panel = ImageFileFormat::loadFrom(BinaryData::Panel_png, BinaryData::Panel_pngSize);
    static constexpr int expressionPage = 6;
    static constexpr int panelOrder[] = {0, 1, 8, 7, expressionPage, 11, 2, 3, 4, 5, 9, 10};
    static bool responseKeys(int i) {
        return i == ChorusModel || i == LReset1 || i == LReset2 || i == Reset3 || i == Type1 || i == Type2 ||
               i == Wave3;
    }
    static bool voiceKey(int i) {
        return i == Sync || i == Latch || i == Mode || i == NotePriority || i == MonoTrigger || i == GlideMode;
    }
    int meters[3]{};
    int hoverParam = -1;
    String expressionHelp(int i) const {
        if (i >= VelocityMap && i < StackMode) {
            bool key = i >= KeyMap;
            int k = i - (key ? KeyMap : VelocityMap);
            String lead = key ? "On higher notes, positive depth " : "On harder strikes, positive depth ";
            if (k < 6) {
                const char *action[] = {"increases level. Negative depth reduces it.",
                                        "opens the filter. Negative depth closes it.",
                                        "increases resonance.",
                                        "adds drive.",
                                        "widens the pulse.",
                                        "pans to the right."};
                return lead + action[k];
            }
            String env = k < 10 ? "amp" : "filter";
            int stage = (k - 6) % 4;
            if (stage == 2)
                return lead + "raises the held " + env + " envelope level. Use Release for a longer tail.";
            return lead + "lengthens the " + env + " " +
                   String(specs[i].name).fromLastOccurrenceOf(" ", false, false).toLowerCase() +
                   ". Negative depth shortens it.";
        }
        switch (i) {
        case Vel:
            return "Amp sensitivity attenuates softer notes. Level trim works in both directions around velocity "
                   "64.";
        case VelocityPitch:
            return "Velocity 64 keeps the played pitch. Harder and softer notes shift in opposite directions.";
        case KeyPitch:
            return "Extra pitch across the keyboard. MIDI 60 stays in tune. Full depth is reached two octaves "
                   "away.";
        case PressurePitch:
            return "Channel aftertouch shifts held notes by this many semitones at full pressure.";
        case WheelPitch:
            return "The mod wheel shifts all notes by this many semitones at full travel. Double-click the wheel "
                   "to reset.";
        case FilterVel:
            return "Env depth reduces the filter envelope on soft notes. Cutoff shifts the filter directly.";
        case FilterKey:
            return "Env speed shortens filter envelope times on higher keys and lengthens them on lower keys.";
        case JKeyA:
        case JKeyF:
            return "J speed scales the J envelope rate with key position. Higher notes play faster.";
        case PVelA:
        case PVelF:
            return "P depth reduces the P envelope output on soft notes.";
        case PVel:
            return "P cutoff adds the P filter's own velocity response to the main cutoff mapping.";
        case Touch:
            return "Press harder after the strike to add LFO 1 vibrato across the MIDI channel.";
        case Vib:
            return "Base vibrato is always present when LFO 1 is on. Set it to zero for controller-only vibrato.";
        case PressureCut:
            return "Channel pressure shifts cutoff by the displayed number of octaves at full pressure.";
        case PressureLevel:
            return "Channel pressure raises or lowers the volume of all held notes.";
        case WheelVib:
            return "The mod wheel adds LFO 1 vibrato on top of base and aftertouch vibrato.";
        case WheelCut:
            return "The mod wheel shifts cutoff independently of the amp envelope.";
        case AddDepth:
            return "Env + wheel sends both the amp envelope and mod wheel to cutoff. It can change the attack "
                   "with the wheel down.";
        case Bend:
            return "Sets the pitch bend range in semitones in either direction.";
        default:
            return {};
        }
    }
    TextButton pitchSelect, maps{"Velocity & key response"}, lfoLink{"Vibrato settings"};
    static Point<int> meterOrigin(int k) {
        return k == 0 ? Point<int>(353, 127) : Point<int>(34 + 533 * (k - 1), 516);
    }
    TextButton routes[4], dirtKeys[8];
    int shownDirt = -1, shownChorus = -1;
    void enableDirt() {
        if (!enabled(OnDirt))
            change(OnDirt, 1);
        if (!enabled(Bypass))
            change(Bypass, 0);
    }
    TextButton tabs[12], stop{"Panic"}, prev{"<"}, next{">"}, init{"INIT"}, undo{"Undo"};
    struct Control {
        Label label;
        Slider knob;
        ComboBox choice;
        TextButton button;
        OwnedArray<TextButton> otherKeys;
        TextButton &key(int k) { return k == 0 ? button : *otherKeys[k - 1]; }
        std::unique_ptr<State::SliderAttachment> sa;
        std::unique_ptr<DivisionDial> division;
        std::unique_ptr<State::ComboBoxAttachment> ca;
        int gate = -1;
    };
    Control controls[SeqEnable];
    TextButton chaosStrip[2];
    int page = 0, shownBank = -1, shownMix = -1, shownFilter = -1, styles[2]{-1, -1}, ltype[2]{-1, -1};

    struct Readout : Component {
        String name, amount;
        void paint(Graphics &g) override {
            auto r = getLocalBounds().toFloat().reduced(2);
            g.setColour(Colour(0xff0e0d0d));
            g.fillRoundedRectangle(r, 7);
            g.setColour(copper);
            g.drawRoundedRectangle(r, 7, 1.5f);
            g.setColour(cream);
            g.setFont(panelHeading());
            g.drawFittedText(name, 7, 5, getWidth() - 14, 19, Justification::centred, 1);
            g.setColour(copper);
            g.setFont(digits(18.f));
            g.drawText(amount, 5, 23, getWidth() - 10, 31, Justification::centred);
        }
    } bubble;
    int moving = -1;
    double hideAt = 0;
    void readout(int i) {
        auto &k = controls[i].knob;
        auto r = k.getBounds();
        bubble.name = i == Rate ? "Division  /  before swing" : labelFor(i);
        if (i >= A && i <= FR)
            bubble.name = String(i >= FA ? "Filter" : "Amp") + " " +
                          StringArray{"Attack", "Decay", "Sustain", "Release"}[(i - A) % 4];
        if (i >= Direct && i < OnA)
            bubble.name =
                StringArray{"Amp env", "Filter env", "LFO 1", "LFO 2"}[(i - Direct) / 8] + " to " + specs[i].name;
        bubble.amount =
            controls[i].division ? k.getTextFromValue(k.getValue()) : formatted(i, float(k.getValue()));
        if (i == Rate) {
            float host = synth.lfoHistory.host.load();
            float bpm = value(Sync) && host > 0 ? jlimit(40.f, 400.f, host) : value(Tempo);
            float ms = 60000.f * arpBeats[controls[i].division->choice(k.getValue())] / bpm;
            bubble.amount += "   " + String(ms, 1) + " ms";
        }
        bubble.setBounds(jlimit(15, getWidth() - 211, r.getCentreX() - 98),
                         r.getY() > 86 ? r.getY() - 82 : r.getBottom() + 3, 196, 59);
        bubble.setVisible(true);
        bubble.toFront(false);
        bubble.repaint();
    }
    struct Plate {
        int x, y, w, h;
        String text;
        Colour color;
    };
    std::vector<Plate> plates;
    float value(int i) const { return synth.values[i]->load(); }
    void change(int i, float val) {
        auto *par = synth.state.getParameter(idFor(i));
        par->beginChangeGesture();
        par->setValueNotifyingHost(par->convertTo0to1(val));
        par->endChangeGesture();
    }
    bool enabled(int i) const {
        return i == Bypass ? !value(i) : i == OnArp ? value(i) && value(Arp) : value(i) > 0;
    }
    void flip(int i) {
        bool on = !enabled(i);
        if (i == OnArp && on && !value(Arp))
            change(Arp, 1);
        if (i >= OnDirt && i <= OnMaster && on)
            change(Bypass, 0);
        change(i, i == Bypass ? !on : on);
        timerCallback();
        repaint();
    }
    void checkpoint() {
        history.commit();
        undo.setEnabled(!history.done.empty());
        redo.setEnabled(!history.undone.empty());
        grid.actions[4].setEnabled(undo.isEnabled());
    }
    void recall(bool forward) {
        history.move(forward);
        checkpoint();
        resized();
        timerCallback();
        repaint();
    }
    void mouseDown(const MouseEvent &event) override {
        // The grid has already drawn its first cell by the time the parent listener runs.
        if (moving < 0 && event.originalComponent != &grid)
            checkpoint();
    }
    void mouseUp(const MouseEvent &) override {
        if (moving < 0)
            checkpoint();
    }
    bool keyPressed(const KeyPress &k) override {
        if (learn.isVisible() && k == KeyPress::escapeKey) {
            setLearn(false);
            return true;
        }
        if (k.getModifiers().isCommandDown() && k.getKeyCode() == 'Z') {
            recall(k.getModifiers().isShiftDown());
            return true;
        }
        return false;
    }
    void use(int n) {
        history.beginSound();
        if (n == 9)
            page = 0;
        synth.load(n);
        checkpoint();
        resized();
        timerCallback();
        repaint();
    }
    void learnTargets() {
        if (!learn.isVisible())
            return;
        learn.targets.clear();
        for (int i = 0; i < SeqEnable; i++) {
            auto &c = controls[i];
            learn.add(c.knob, i);
            if (i != Bank && i != Mixer)
                learn.add(c.choice, i);
            learn.add(c.button, i);
            for (auto *b : c.otherKeys)
                learn.add(*b, i);
        }
        for (auto &b : dirtKeys)
            learn.add(b, DirtModel);
        if (grid.isVisible()) {
            learn.add(grid.mode, SeqEnable);
            for (int i = 0; i < 4; i++)
                learn.add(grid.picks[i], grid.ids[i]);
            auto bounds = grid.getBounds();
            learn.targets.push_back(
                {Rectangle<int>(171, 6, 66, 31).translated(bounds.getX(), bounds.getY()), SeqLength});
            int n = grid.length(grid.focusRow);
            for (int c = 0; c < n; c++) {
                int x = grid.edge(c, n);
                learn.targets.push_back({Rectangle<int>(x, grid.laneTop, grid.edge(c + 1, n) - x, 90)
                                             .translated(bounds.getX(), bounds.getY()),
                                         cellId(c, grid.focusRow)});
            }
        }
        learn.repaint();
    }
    void showLearn(String line) {
        midiStatus.setText(line, dontSendNotification);
        learn.repaint();
    }
    void setLearn(bool on) {
        synth.mapping.cancel();
        mapKey.setToggleState(on, dontSendNotification);
        mapKey.setButtonText(on ? "Done" : "MIDI Map");
        stereo.setVisible(!on);
        midiStatus.setVisible(on);
        learn.setVisible(on);
        if (on) {
            learn.toFront(false);
            learnTargets();
            showLearn("Select a control, then move a MIDI CC\nRight-click a control to unmap");
        }
    }
    void selectLearn(int id, bool remove) {
        auto &m = synth.mapping;
        m.cancel();
        if (remove) {
            history.bind(id, 0);
            checkpoint();
            showLearn(labelFor(id) + "  /  Unmapped");
            return;
        }
        m.arm(id);
        int key = m.slots[id].key.load();
        showLearn(labelFor(id) + "\n" + (key ? MidiLearn::caption(key) + "   /   " : "") + "Move a CC");
    }
    void pollLearn() {
        auto &m = synth.mapping;
        if (int event = m.received.exchange(0)) {
            int i = event / 4096 - 1, key = event % 4096;
            if (i != m.armed.load() || i < 0)
                return;
            m.cancel();
            history.bind(i, key);
            checkpoint();
            showLearn(labelFor(i) + "  /  " + MidiLearn::caption(key) + "\nSelect another control or press Done");
        }
    }
    int bankIndex() const { return value(DigitalBank) ? 4 : int(value(Bank)); }
    int mixerIndex() const { return value(BusModel) ? 3 + int(value(BusModel)) : int(value(Mixer)); }
    void fillPrograms() {
        program.clear(dontSendNotification);
        program.setTextWhenNothingSelected("Load FX preset...");
        for (int k = 0; k < 16; k++)
            program.addItem(spacePage ? MoonHallIITitles[k] : TideEchoIITitles[k], k + 1);
    }
    void recallSpace(int n) {
        if (n < 0 || n >= 16)
            return;
        for (int k = 0; k < 32; k++) {
            int id = spacePage ? MoonHallIIIds[k] : TideEchoIIIds[k];
            change(id, spaceValue(id, spacePage ? MoonHallIIBank[n][k] : TideEchoIIBank[n][k]));
        }
        change(TideModSync + spacePage, 0);
        change(EchoEngine + spacePage, 1);
        change(OnEcho + spacePage, 1);
        change(Bypass, 0);
        program.setSelectedId(0, dontSendNotification);
        timerCallback();
        repaint();
    }
    Editor(Instrument &s, File folder = PresetBrowser::location())
        : AudioProcessorEditor(s), synth(s), keyboard(s.keys, MidiKeyboardComponent::horizontalKeyboard),
          browser(s, folder) {
        setLookAndFeel(&skin);
        addChildComponent(learn);
        addChildComponent(midiStatus);
        midiStatus.setFont(silk(12));
        midiStatus.setColour(Label::textColourId, phosphor);
        midiStatus.setJustificationType(Justification::centred);
        learn.select = [this](int id, bool remove) { selectLearn(id, remove); };
        mapKey.getProperties().set("rocker", true);
        mapKey.onClick = [this] { setLearn(!learn.isVisible()); };
        addAndMakeVisible(mapKey);
        addAndMakeVisible(redo);
        redo.getProperties().set("deck", true);
        grid.boundary = [this] { checkpoint(); };
        grid.undo = [this] { recall(false); };
        addChildComponent(grid);
        grid.setBounds(21, 212, 1058, 381);
        grid.set = [this](int id, float v) { change(id, v); };
        auto modes = StringArray::fromTokens(specs[DirtModel].options, "|", "");
        for (int k = 0; k < 8; k++) {
            auto &key = dirtKeys[k];
            addChildComponent(key);
            key.getProperties().set("dirtKey", true);
            key.setButtonText(modes[k].toUpperCase());
            key.onClick = [this, k] {
                change(DirtModel, k);
                enableDirt();
                timerCallback();
                repaint();
            };
        }
        addChildComponent(spaceSelect);
        addChildComponent(program);
        spaceSelect.addItem("Echo", 1);
        spaceSelect.addItem("Reverb", 2);
        spaceSelect.setSelectedId(1, dontSendNotification);
        fillPrograms();
        spaceSelect.onChange = [this] {
            spacePage = spaceSelect.getSelectedId() - 1;
            fillPrograms();
            resized();
            timerCallback();
            repaint();
        };
        program.onChange = [this] { recallSpace(program.getSelectedId() - 1); };
        addAndMakeVisible(menu);
        addChildComponent(browser);
        browser.changed = [this] {
            fillMenu();
            if (shownGeneration != synth.generation.load())
                updateIdentity();
        };
        browser.recalled = [this](const SoundEntry &item) {
            history.beginSound();
            synth.applyPatch(item.factory, item.data, item.factory < 0 ? item.name : String(),
                             item.factory < 0 ? item.category : String());
            checkpoint();
            timerCallback();
            repaint();
        };
        fillMenu();
        menu.getProperties().set("patch", true);
        menu.setColour(ComboBox::textColourId, phosphor);
        addAndMakeVisible(stereo);
        addAndMakeVisible(lfoDisplay);
        controls[Gain].knob.getProperties().set("master", true);
        for (auto *b : {&init, &undo, &stop})
            b->getProperties().set("deck", true);
        menu.setJustificationType(Justification::centred);
        menu.onChange = [this] {
            int i = menu.getSelectedId() - 1;
            if (i >= 0)
                browser.loadEntry(i);
            menu.setSelectedId(browser.currentIndex() + 1, dontSendNotification);
        };
        const char *titles[] = {"SOUND",      "VOICE",  "LFO / ENV", "MODULATION", "MATRIX",  "EFFECTS",
                                "EXPRESSION", "ANALOG", "SIGNAL",    "SPACE",      "PRESETS", "ARP / SEQ"};
        for (int i = 0; i < 4; ++i) {
            addChildComponent(routes[i]);
            routes[i].getProperties().set("route", true);
            routes[i].setMouseCursor(MouseCursor::PointingHandCursor);
            routes[i].onClick = [this] { tabs[4].onClick(); };
        }
        for (auto *key : {&maps, &lfoLink}) {
            addChildComponent(*key);
            key->getProperties().set("route", true);
            key->setMouseCursor(MouseCursor::PointingHandCursor);
        }
        for (auto &scope : scopes)
            addChildComponent(scope);
        for (int id : clocks) {
            auto &key = beatKey(id);
            addChildComponent(key);
            key.getProperties().set("rocker", true);
            key.setMouseCursor(MouseCursor::PointingHandCursor);
            key.setTooltip(labelFor(id) + "  /  Click to switch between free time and beats.");
            key.onClick = [this, id] {
                auto &b = beatKey(id);
                if (value(id)) {
                    b.lastDivision = int(value(id));
                    change(id, 0);
                } else {
                    int initial = id == DSync                                    ? 3
                                  : id == EchoSync || id == PreSync              ? 2
                                  : id == Clock1 || id == Clock2 || id == Clock3 ? 3
                                                                                 : 4;
                    change(id, b.lastDivision ? b.lastDivision : initial);
                }
                timerCallback();
            };
        }
        for (int j = 0; j < 2; ++j) {
            auto &key = chaosStrip[j];
            addChildComponent(key);
            key.getProperties().set("route", true);
            key.setButtonText("CHAOS");
            key.onClick = [this] { tabs[2].onClick(); };
        }
        addChildComponent(pitchSelect);
        pitchSelect.getProperties().set("route", true);
        pitchSelect.setTooltip("Cycle pitch routes 1, 2 and 3. Active routes add together.");
        pitchSelect.onClick = [this] {
            pitchSlot = (pitchSlot + 1) % 3;
            resized();
            repaint();
        };
        maps.onClick = [this] { tabs[expressionPage].onClick(); };
        lfoLink.onClick = [this] { tabs[2].onClick(); };
        for (int j = 0; j < 12; j++) {
            auto &t = tabs[j];
            t.getProperties().set("selector", true);
            addChildComponent(t);
            t.setButtonText(titles[j]);
            t.onClick = [this, j] {
                page = j;
                if (j == 10)
                    browser.scan();
                resized();
                timerCallback();
                repaint();
            };
        }
        for (auto *b : {&stop, &prev, &next, &init, &undo})
            addAndMakeVisible(b);
        stop.onClick = [this] { synth.resetNotes = true; };
        prev.onClick = [this] { stepPreset(-1); };
        next.onClick = [this] { stepPreset(1); };
        init.onClick = [this] { use(9); };
        undo.onClick = [this] { recall(false); };
        redo.onClick = [this] { recall(true); };
        checkpoint();
        for (int i = 0; i < SeqEnable; i++) {
            auto &c = controls[i];
            auto spec = specs[i];
            addChildComponent(c.label);
            c.label.setJustificationType(Justification::centred);
            c.label.setColour(Label::textColourId, cream);
            c.label.setFont(dialCaption());
            if (responseKeys(i)) {
                auto options = StringArray::fromTokens(spec.options, "|", "");
                for (int k = 0; k < options.size(); ++k) {
                    if (k)
                        c.otherKeys.add(new TextButton());
                    auto &button = c.key(k);
                    addChildComponent(button);
                    button.setTitle(labelFor(i) + " " + options[k]);
                    button.setTooltip(options[k]);
                    button.getProperties().set("rocker", true);
                    if (i == Wave3 && k < 5)
                        button.getProperties().set("wave", k);
                    button.setButtonText(i == ChorusModel && !k ? "Orig" : options[k]);
                    button.onClick = [this, i, k] {
                        change(i, k);
                        if (i == ChorusModel) {
                            if (!enabled(OnChorus))
                                change(OnChorus, 1);
                            if (!enabled(Bypass))
                                change(Bypass, 0);
                        }
                        timerCallback();
                    };
                }
            } else if (voiceKey(i)) {
                addChildComponent(c.button);
                c.button.setTitle(labelFor(i));
                c.button.getProperties().set("rocker", true);
                c.button.onClick = [this, i] {
                    change(i, (int(value(i)) + 1) % (int(specs[i].hi) + 1));
                    timerCallback();
                };
            } else if ((i >= OnA && i <= OnMaster) || i == Bypass) {
                addChildComponent(c.button);
                c.button.onClick = [this, i] { flip(i); };
                c.button.setTitle(labelFor(i));
                c.button.getProperties().set("rocker", true);
            } else if (spec.options && !steppedDial(i)) {
                addChildComponent(c.choice);
                c.choice.addItemList(StringArray::fromTokens(spec.options, "|", ""), 1);
                if (i == Bank || i == Mixer) {
                    if (i == Bank)
                        c.choice.addItem("Digital", 5);
                    else {
                        c.choice.addItem("Tube", 5);
                        c.choice.addItem("Ring", 6);
                        c.choice.addItem("Fold", 7);
                    }
                    c.choice.onChange = [this, i] {
                        int n = controls[i].choice.getSelectedId() - 1;
                        if (n < 0)
                            return;
                        if (n < 4)
                            change(i, n);
                        change(i == Bank ? DigitalBank : BusModel, n < 4 ? 0 : n - 3);
                        timerCallback();
                        repaint();
                    };
                } else
                    c.ca = std::make_unique<State::ComboBoxAttachment>(s.state, idFor(i), c.choice);
            } else {
                addChildComponent(c.knob);
                bool fader = i >= A && i <= FR;
                c.knob.setSliderStyle(fader ? Slider::LinearVertical : Slider::RotaryHorizontalVerticalDrag);
                c.knob.setTextBoxStyle(Slider::TextBoxBelow, true, 80, 17);
                c.knob.setColour(Slider::rotarySliderFillColourId,
                                 (i >= Direct && i < OnA) || i >= KeyMap ? sage : copper);
                if (steppedDial(i) && i != Arp)
                    c.division = std::make_unique<DivisionDial>(i, c.knob, *s.state.getParameter(idFor(i)));
                else
                    c.sa = std::make_unique<State::SliderAttachment>(s.state, idFor(i), c.knob);
                if (steppedDial(i)) {
                    c.knob.getProperties().set("detents", true);
                    if (!c.division)
                        c.knob.textFromValueFunction = [i](double v) { return formatted(i, float(v)); };
                    c.knob.updateText();
                }
                if (i == Gain) {
                    c.knob.textFromValueFunction = [](double v) { return "OUT " + String(v, 1) + "dB"; };
                    c.knob.updateText();
                }
                if (!c.division)
                    c.knob.setMouseDragSensitivity(
                        (i >= VelocityPitch && i <= MixPitch) || i == PitchDepth || i == PitchEnv ? 270 : 175);
                if (c.division) {
                    int code = int(preset(9)[i]);
                    if (!code && i != Rate)
                        code = (i == EchoSync || i == PreSync) ? 2 : 3;
                    c.knob.setDoubleClickReturnValue(true, c.division->position(code));
                } else
                    c.knob.setDoubleClickReturnValue(true, preset(9)[i]);
            }
            if (c.ca || c.sa || c.division) {
                if (c.sa || c.division)
                    c.knob.onDragEnd = [this, i] {
                        if (moving == i) {
                            readout(i);
                            moving = -1;
                            hideAt = juce::Time::getMillisecondCounterHiRes() + 650;
                        }
                    };
                if (c.sa || c.division)
                    c.knob.onDragStart = [this, i] {
                        if (i == Dirt || i == Tone || (i > DirtModel && i <= DirtTrim))
                            enableDirt();
                        moving = i;
                        readout(i);
                        if ((i == WheelVib || i == Touch || i == Vib) && !enabled(OnL1))
                            change(OnL1, 1);
                        if ((i >= MixPitch && i <= MixPan) || i == PitchEnv || i == PitchDepth) {
                            int source = i == PitchDepth
                                             ? secondPitchSource(int(value(PitchSource)))
                                             : int(value(i == PitchEnv ? PitchCRoute : PitchRoute + i - MixPitch));
                            if (!source && !enabled(OnL1) && !enabled(OnL2))
                                change(OnL1, 1);
                            if ((source == 1 || source == 2) && !enabled(OnL1 + source - 1))
                                change(OnL1 + source - 1, 1);
                        }
                        if (i == CrossL) {
                            if (!enabled(OnL1))
                                change(OnL1, 1);
                            if (!enabled(OnL2))
                                change(OnL2, 1);
                        }
                        if ((i == L1 || i == L2) && !enabled(i == L1 ? OnL1 : OnL2))
                            change(i == L1 ? OnL1 : OnL2, 1);
                        if (i == DigMod && !enabled(OnL2))
                            change(OnL2, 1);
                        if ((i >= Direct && i < OnA) || (i >= AuxDirect && i <= EndDirect)) {
                            if (!enabled(OnDirect))
                                change(OnDirect, 1);
                            if (i >= Direct + 16 && i < OnA && !enabled(OnL1 + (i - Direct - 16) / 8))
                                change(OnL1 + (i - Direct - 16) / 8, 1);
                        }
                        if (i >= Matrix && i < Fx && !enabled(OnMatrix))
                            change(OnMatrix, 1);
                    };
                auto reset = [this, i] {
                    if (moving == i)
                        readout(i);
                    if (!page || page == 1 || page >= 8 || i == EchoEngine || i == VerbEngine)
                        repaint();
                };
                if (i >= PitchRoute && i <= PanRoute) {
                    c.choice.onChange = [this, i, reset] {
                        // Parameter attachments also update choices during preset recall. Only auto-enable
                        // the source during an explicit knob gesture, so loading never mutates a preset.
                        reset();
                        timerCallback();
                    };
                } else if (c.ca)
                    c.choice.onChange = reset;
                else
                    c.knob.onValueChange = reset;
            }
        }
        addAndMakeVisible(pitchWheel);
        addAndMakeVisible(modWheel);
        addAndMakeVisible(keyboard);
        keyboard.setLowestVisibleKey(36);
        keyboard.setKeyWidth(24);
        keyboard.setColour(MidiKeyboardComponent::whiteNoteColourId, cream);
        keyboard.setColour(MidiKeyboardComponent::keyDownOverlayColourId, copper);
        bubble.setInterceptsMouseClicks(false, false);
        bubble.setAlwaysOnTop(true);
        addChildComponent(bubble);
        addMouseListener(this, true);
        setSize(1100, 830);
        timerCallback();
        startTimerHz(12);
    }
    ~Editor() override {
        removeMouseListener(this);
        synth.mapping.cancel();
        pitchWheel.release();
        stopTimer();
        setLookAndFeel(nullptr);
    }
    void timerCallback() override {
        if (learn.isVisible()) {
            pollLearn();
            learnTargets();
        }
        if (!history.current.sound && !ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown() && moving < 0)
            checkpoint();
        if (synth.pendingBend.load() == Instrument::idleWheel)
            pitchWheel.follow(synth.lastBend.load());
        if (synth.pendingMod.load() == Instrument::idleWheel)
            modWheel.follow(synth.lastWheel.load() / 127.f);
        if (page == expressionPage) {
            int hovered = moving;
            if (hovered < 0)
                for (int i = 0; i < SeqEnable; ++i) {
                    auto &c = controls[i];
                    if (c.knob.isVisible() && (c.knob.isMouseOver(true) || c.label.isMouseOver(true))) {
                        hovered = i;
                        break;
                    }
                }
            if (hovered != hoverParam) {
                hoverParam = hovered;
                repaint(22, 596, 1056, 27);
            }
            // Existing matrix assignments add to the dedicated performance depths.
            constexpr int sourceIds[] = {5, 7, 6, 8};
            for (int k = 0; k < 4; ++k) {
                int count = 0, target = 0;
                if (enabled(OnMatrix))
                    for (int i = Matrix; i < Fx; i += 3)
                        if (value(i) == sourceIds[k] && value(i + 2) != 0) {
                            ++count;
                            target = int(value(i + 1));
                        }
                routes[k].setVisible(count > 0);
                if (count)
                    routes[k].setButtonText("Matrix  /  " + (count == 1
                                                                 ? controls[Matrix + 1].choice.getItemText(target)
                                                                 : String(count) + " routes"));
            }
            int input[] = {synth.lastVelocity.load(), synth.lastPressure.load(), synth.lastWheel.load()};
            for (int k = 0; k < 3; k++)
                if (meters[k] != input[k]) {
                    meters[k] = input[k];
                    {
                        auto pos = meterOrigin(k);
                        repaint(pos.x, pos.y - 5, 175, 24);
                    }
                }
        }
        if (moving < 0 && bubble.isVisible() && juce::Time::getMillisecondCounterHiRes() >= hideAt)
            bubble.setVisible(false);
        if (timingChanged() || chaos3 != (value(Wave3) == 5) ||
            (!extraPitch && (value(PitchDepth) || value(PitchEnv))) || shownChorus != value(ChorusModel) ||
            shownDirt != value(DirtModel) || fxChoice != value(EchoEngine) + 2 * value(VerbEngine) ||
            circuit != value(Cascade) || shownHP != value(HPMode) || shownBank != bankIndex() ||
            shownMix != mixerIndex() || shownFilter != value(Model) || styles[0] != value(StyleA) ||
            styles[1] != value(StyleF) || ltype[0] != value(Type1) || ltype[1] != value(Type2)) {
            resized();
            repaint();
        }
        if (shownGeneration != synth.generation.load())
            updateIdentity();
        for (int i = 0; i < SeqEnable; i++) {
            auto &c = controls[i];
            if (c.button.isVisible()) {
                if (responseKeys(i)) {
                    const bool lit = c.gate < 0 || enabled(c.gate);
                    for (int k = 0; k <= c.otherKeys.size(); ++k) {
                        c.key(k).setToggleState(k == int(value(i)), dontSendNotification);
                        c.key(k).setAlpha(lit ? 1.f : .65f);
                    }
                    continue;
                }
                if (voiceKey(i)) {
                    auto options = StringArray::fromTokens(specs[i].options, "|", "");
                    c.button.setButtonText(i == Mode && !value(Mode) && value(StackMode) ? String("Poly 6")
                                                                                         : options[int(value(i))]);
                    c.button.setToggleState(value(i) != 0, dontSendNotification);
                    bool active = !(i == MonoTrigger || i == NotePriority) || value(Mode);
                    c.button.setEnabled(active);
                    c.button.setAlpha(active ? 1.f : .5f);
                    c.label.setAlpha(active ? 1.f : .55f);
                    continue;
                }
                bool on = enabled(i);
                String prefix = i == OnArp    ? "ARP  "
                                : i == Bypass ? "FX  "
                                : i == OnL1   ? "L1  "
                                : i == OnL2   ? "L2  "
                                              : "";
                c.button.setButtonText(prefix + (on ? "ON" : "OFF"));
                c.button.setToggleState(on, dontSendNotification);
            }
            if (!c.knob.isVisible() && !c.choice.isVisible())
                continue;
            bool active = c.gate < 0 || enabled(c.gate);
            if ((i == WheelVib || i == Touch || i == Vib) && !enabled(OnL1))
                active = false;
            if (i == DigMod && !enabled(OnL2))
                active = false;
            bool strip = (c.knob.isVisible() ? c.knob.getY() : c.choice.getY()) >= 626;

            if ((i >= MixPitch && i <= MixPan) || i == PitchEnv || i == PitchDepth) {
                int source = i == PitchDepth ? secondPitchSource(int(value(PitchSource)))
                                             : int(value(i == PitchEnv ? PitchCRoute : PitchRoute + i - MixPitch));
                if (!source && !enabled(OnL1) && !enabled(OnL2))
                    active = false;
                if ((source == 1 || source == 2) && !enabled(OnL1 + source - 1))
                    active = false;
            }
            if (page == 9 && !strip && i != Gain && i != EchoEngine && i != VerbEngine) {
                int k = spacePage;
                auto *ids = k ? MoonHallIIIds : TideEchoIIIds;
                if (!value(EchoEngine + k) || value(Bypass) || !enabled(OnEcho + k))
                    active = false;
                if ((i == ids[k ? 3 : 1] && value(ids[12])) || (i == ids[25] && value(ids[14])) ||
                    (i == ids[30] && value(ids[15])))
                    active = false;
            }
            if (page == 5 && i == TideTime && value(EchoEngine) && value(TideEchoIIIds[12]))
                active = false;
            if (page == 5 && i == MoonPre && value(VerbEngine) && value(MoonHallIIIds[12]))
                active = false;
            if (page == 5 && !strip && i != Gain && value(Bypass))
                active = false;
            if ((i == Tune || i == Fine || i == RatioB || i == Hard) && shownBank == 0 && value(CoreB) == 3)
                active = false;
            if (i >= Direct + 16 && i < OnA && !enabled(OnL1 + (i - Direct - 16) / 8))
                active = false;

            const int column = (i >= AuxDirect && i <= EndDirect) ? (i - AuxDirect) % 8 : (i - Direct) % 8;
            if (((i >= Direct && i < OnA) || (i >= AuxDirect && i <= EndDirect)) &&
                ((shownBank == 2 && column == 1) || (shownBank >= 2 && column == 2)))
                active = false;
            if (i == R || i == FR) {
                int j = i == FR, link = value(StyleA + j) ? 0 : int(value(DReleaseA + j));
                c.knob.setEnabled(!link);
                auto boxStyle = link ? Slider::NoTextBox : Slider::TextBoxBelow;
                if (c.knob.getTextBoxPosition() != boxStyle)
                    c.knob.setTextBoxStyle(boxStyle, true, 80, 17);
                auto label = link ? formatted(i, link == 1 ? value(D + 4 * j) : .012f) : String("RELEASE");
                if (c.label.getText() != label)
                    c.label.setText(label, dontSendNotification);
                if (link)
                    active = false;
            }
            if ((i == PairTune || i == PairPan) && !value(StackMode))
                active = false;
            if ((i == Grit && !value(Cascade)) || ((i == Cascade || i == Grit || i == DSlope) && value(Model)))
                active = false;
            if (i == JDepth && !value(JPwm))
                active = false;
            if (i == Track && value(Follow))
                active = false;
            if ((i == L1 && value(Clock1)) || (i == L2 && value(Clock2)))
                active = false;
            float alpha = active ? 1.f : .55f;
            c.knob.setAlpha(alpha);
            c.choice.setAlpha(alpha);
            c.label.setAlpha(alpha);
        }
    }
    void box(int x, int y, int w, int h, String title = "", Colour col = copper) {
        plates.push_back({x, y, w, h, title, col});
    }
    void power(int i, int x, int y, int w = 58, int h = 29) {
        auto &b = controls[i].button;
        b.setBounds(x, y, w, h);
        b.setVisible(true);
    }
    int familyAt(int x, int y) const {
        if (y >= 626)
            return 4;
        if (!page) {
            if (y >= 417)
                return styles[x >= 553];
            if (x < 514)
                return shownBank == 4 ? 4 : shownBank ? shownBank - 1 : 4;
            if (x < 753)
                return shownMix < 3 ? shownMix : 4;
            return shownFilter == 0 && circuit ? 3 : shownFilter < 3 ? shownFilter : 4;
        }
        if (page == 1 && y < 352)
            return shownBank == 4 ? 4 : shownBank ? shownBank - 1 : 4;
        if (page == 2 && y >= 215 && y < 407)
            return ltype[y >= 311];
        if (page == 7 && y >= 270 && y < 434 && x < 554)
            return circuit ? 3 : 0;
        return 4;
    }
    void put(int i, int x, int y, int w, int h, String name = "", int gate = -1) {
        auto &c = controls[i];
        c.gate = gate;
        int family = i == Gain ? 0 : familyAt(x, y);
        c.knob.setLookAndFeel(skins[family]);
        c.choice.setLookAndFeel(skins[family]);
        if (c.sa || c.division) {
            bool linear =
                (!page &&
                 ((family == 1 && (i == LevelA || i == LevelB || i == Width || i == JDepth || i == Sub ||
                                   i == Noise || i == Trim || i == Cut || i == Res || i == Drive || i == Track ||
                                   i == Env || (i >= A && i <= FR) || i == JKeyA || i == JKeyF)) ||
                  (family == 3 && (i == Cut || i == Res || i == Track || i == Env || i == Grit))));
            c.knob.setSliderStyle(linear ? Slider::LinearVertical : Slider::RotaryHorizontalVerticalDrag);
            if (i == Noise) {
                // UI taper only. Keep host automation and the mixer's linear gain unchanged.
                c.knob.setSliderSnapsToMousePosition(!linear);
                c.knob.setMouseDragSensitivity(linear ? 300 : 175);
                c.knob.setNormalisableRange(NormalisableRange<double>(0., 1., 0., linear ? .5 : 1.));
            }
        }
        int title = name == "-" ? 0 : 19;
        if (title) {
            c.label.setText((name.isEmpty() ? specs[i].name : name).toUpperCase(), dontSendNotification);
            c.label.setBounds(x, y, w, title);
            c.label.setVisible(true);
        }
        if (responseKeys(i)) {
            int count = 1 + c.otherKeys.size();
            int width = i == Wave3 ? 27 : std::min(58, (w - 4) / count);
            for (int k = 0; k < count; ++k) {
                auto &button = c.key(k);
                button.setBounds(x + (i == Wave3 ? 1 : (w - width * count) / 2) + k * width,
                                 y + title + (h - title - 27) / 2, i == Wave3 && k == 5 ? 45 : width - 1, 27);
                button.setVisible(true);
            }
        } else if (voiceKey(i)) {
            if (i == Latch || i == Sync)
                power(i, x + (w - 73) / 2, y + title + (h - title - 28) / 2, 73, 28);
            else
                power(i, x + 2, y + title, w - 4, 30);
        } else if (specs[i].options && !steppedDial(i)) {
            c.choice.setBounds(x + 3, y + title + (h - title - 30) / 2, w - 6, 30);
            c.choice.setVisible(true);
        } else {
            c.knob.setBounds(x, y + title, w, h - title);
            c.knob.setVisible(true);
        }
    }
    void row(int x, int y, int w, int h, std::initializer_list<int> list, int gate = -1) {
        int dx = w / int(list.size());
        for (int i : list) {
            put(i, x, y, dx, h, "", gate);
            x += dx;
        }
    }
    void resized() override {
        moving = hoverParam = -1;
        bubble.setVisible(false);
        plates.clear();
        for (int id : clocks) {
            auto &key = beatKey(id);
            key.setVisible(false);
            key.synced = value(id) != 0;
        }
        for (auto &link : routes)
            link.setVisible(false);
        for (auto &c : controls) {
            c.knob.setVisible(false);
            c.choice.setVisible(false);
            c.label.setVisible(false);
            c.button.setVisible(false);
            for (auto *key : c.otherKeys)
                key->setVisible(false);
        }
        prev.setBounds(179, 22, 23, 29);
        menu.setBounds(203, 28, 178, 29);
        next.setBounds(381, 22, 23, 29);
        lfoDisplay.setBounds(169, 651, 74, 68);
        stereo.setBounds(414, 15, 271, 42);
        midiStatus.setBounds(stereo.getBounds());
        learn.setBounds(getLocalBounds());
        init.setBounds(700, 10, 115, 22);
        undo.setBounds(700, 34, 57, 24);
        redo.setBounds(758, 34, 57, 24);
        mapKey.setBounds(946, 10, 52, 23);
        power(OnArp, 823, 26, 59, 29);
        power(Bypass, 883, 26, 55, 29);
        stop.setBounds(946, 35, 52, 23);
        put(Gain, 1002, 0, 75, 74, "-");
        int xKey = 22;
        for (int id : panelOrder) {
            constexpr int widths[] = {80, 77, 91, 112, 78, 84, 108, 80, 78, 76, 94, 98};
            int width = widths[id];
            tabs[id].setVisible(true);
            tabs[id].setBounds(xKey + 1, 76, width - 2, 29);
            tabs[id].setToggleState(page == id, dontSendNotification);
            xKey += width;
        }
        browser.setBounds(21, 113, 1058, 480);
        browser.setVisible(page == 10);
        grid.setVisible(page == 11);
        if (page == 11) {
            box(21, 113, 1058, 96, "ARPEGGIATOR");
            row(180, 120, 887, 83, {Arp, Rate, Oct, Gate, Swing, Latch, Tempo, Sync}, OnArp);
            grid.timerCallback();
        }
        pitchWheel.setBounds(24, 743, 46, 76);
        modWheel.setBounds(70, 743, 46, 76);
        keyboard.setBounds(121, 743, 958, 76);
        fxChoice = int(value(EchoEngine) + 2 * value(VerbEngine));
        shownChorus = int(value(ChorusModel));
        shownDirt = int(value(DirtModel));
        for (int k = 0; k < 8; k++) {
            dirtKeys[k].setVisible(page == 5);
            dirtKeys[k].setToggleState(shownDirt == k, dontSendNotification);
            dirtKeys[k].setBounds(163 + k * 102, 119, 100, 30);
        }
        shownBank = bankIndex();
        shownMix = mixerIndex();
        shownHP = int(value(HPMode));
        controls[Bank].choice.setSelectedId(shownBank + 1, dontSendNotification);
        controls[Mixer].choice.setSelectedId(shownMix + 1, dontSendNotification);
        spaceSelect.setVisible(page == 9);
        program.setVisible(page == 9);
        shownFilter = int(value(Model));
        int b = shownBank, m = shownMix, f = shownFilter;
        circuit = int(value(Cascade));
        for (int j = 0; j < 2; j++) {
            styles[j] = int(value(StyleA + j));
            ltype[j] = int(value(Type1 + j));
        }
        if (page == 0) {
            box(21, 113, 486, 297, "OSCILLATORS");
            box(514, 113, 232, 297, "MIXER");
            box(753, 113, 326, 297, "FILTER");
            power(OnFilter, 836, 118, 55, 30);
            put(Bank, 292, 118, 205, 31, "-");
            put(Mixer, 591, 118, 150, 31, "-");
            put(Model, 905, 118, 164, 31, "-");
            controls[Model].choice.changeItemText(1, "D Series");
            if (b != 2) {
                for (int i = 0; i < (b >= 3 ? 2 : 3); i++) {
                    int y = 155 + i * 84;
                    power(OnA + i, 31, y + 31, 53, 26);
                    put(b == 4   ? DigA + i
                        : i == 0 ? WaveA
                        : i == 1 ? WaveB
                                 : WaveC,
                        88, y + 29, 135, 30, "-", OnA + i);
                    if (b == 1 && i < 2) {
                        put(i ? RatioB : RatioA, 226, y + 1, 70, 81, "Range", OnA + i);
                        put(i ? Tune : TuneA, 296, y + 1, 67, 81, "Tune", OnA + i);
                        put(i ? Fine : FineA, 363, y + 1, 67, 81, "Fine", OnA + i);
                        put(i ? LevelB : LevelA, 430, y + 1, 68, 81, "Level", OnA + i);
                        continue;
                    }
                    put(i == 0 ? TuneA : i == 1 ? Tune : TuneC, 228, y + 1, 90, 81, "Tune", OnA + i);
                    put(i == 0 ? FineA : i == 1 ? Fine : FineC, 318, y + 1, 90, 81, "Fine", OnA + i);
                    put(i == 0 ? LevelA : i == 1 ? LevelB : LevelC, 408, y + 1, 90, 81, "Level", OnA + i);
                }
                if (b == 4) {
                    if (m == 3)
                        row(29, 323, 467, 81, {ShapeA, ShapeB, DigMod});
                    else
                        row(29, 323, 467, 81, {ShapeA, ShapeB, DigMod, Blend});
                }
                if (b == 3) {
                    put(Hard, 29, 329, 128, 63, "Sync");
                    put(FM, 161, 323, 110, 81, "B to pitch");
                    put(PWM, 271, 323, 110, 81, "B to width");
                    put(FilterFM, 381, 323, 116, 81, "B to filter");
                }
            } else {
                for (int i = 0; i < 2; i++) {
                    power(OnA + i, 40, 190 + 92 * i, 62, 27);
                }
                put(LevelA, 114, 161, 94, 183, "Saw", OnA);
                put(LevelB, 208, 161, 94, 183, "Pulse", OnB);
                put(Width, 302, 161, 94, 183, "Width", OnB);
                put(JDepth, 396, 161, 94, 183, "PWM depth", OnB);
                put(JRange, 30, 349, 130, 55, "Range");
                put(JPwm, 164, 349, 168, 55, "PWM source", OnB);
                put(JSub, 336, 349, 158, 55, "Sub range", OnSub);
            }
            if (m == 1) {
                put(Trim, 519, 162, 71, 182, "Input");
                power(OnSub, 597, 160, 55, 24);
                power(OnNoise, 669, 160, 55, 24);
                put(Sub, 590, 186, 71, 158, "Sub", OnSub);
                put(Noise, 661, 186, 71, 158, "Noise", OnNoise);
                put(JHP, 519, 349, 101, 55, "High-pass");
                put(HPMode, 621, 349, 115, 55, "HPF / feedback");
            } else {
                put(Trim, 524, 158, 101, 88, "Input");
                if (m >= 4)
                    put(BusAmount, 622, 158, 116, 92, m == 4 ? "Drive" : m == 5 ? "Ring mix" : "Fold");
                else
                    put(m == 0   ? Loop
                        : m == 2 ? PSat
                                 : Blend,
                        622, 158, 116, 92,
                        m == 0   ? "Feedback"
                        : m == 2 ? "VCA color"
                                 : "A / B");
                power(OnSub, 547, 248, 55, 24);
                power(OnNoise, 655, 248, 55, 24);
                put(Sub, 520, 272, 108, 78, "Sub", OnSub);
                put(Noise, 628, 272, 108, 78, "Noise", OnNoise);
                put(HPMode, 529, 350, 201, 54, "HPF / feedback");
            }
            if (f == 1 || (f == 0 && circuit)) {
                put(Cut, 760, 161, 64, 183, "Cutoff", OnFilter);
                put(Res, 824, 161, 60, 183, "Res", OnFilter);
                put(f ? Env : Grit, 884, 161, 66, 183, f ? "Env amt" : "Rough", OnFilter);
                put(Track, 950, 161, 60, 183, "Key", OnFilter);
                if (f) {
                    put(Drive, 1010, 161, 62, 183, "Drive", OnFilter);
                    put(JMode, 763, 349, 148, 55, "Mode", OnFilter);
                    put(JPol, 916, 349, 150, 55, "Polarity", OnFilter);
                } else {
                    put(Env, 1010, 161, 62, 183, "Env amt", OnFilter);
                    put(Drive, 796, 344, 58, 62, "-", OnFilter);
                    put(Cascade, 853, 354, 104, 42, "-", OnFilter);
                    put(DSlope, 959, 354, 109, 42, "-", OnFilter);
                }
            } else {
                put(Cut, 763, 155, 175, 155, "CUTOFF", OnFilter);
                put(Res, 938, 155, 131, 78, f == 0 ? "Emphasis" : "Resonance", OnFilter);
                put(Drive, 938, 233, 131, 78, f == 1 ? "OTA drive" : f == 2 ? "Cell drive" : "Drive", OnFilter);
                put(Env, 761, 314, 103, 89, "Env amount", OnFilter);
                put(Track, 864, 314, 94, 89, "Key track", OnFilter);
                if (f == 0) {
                    put(Cascade, 955, 318, 115, 35, "-", OnFilter);
                    put(DSlope, 955, 360, 115, 35, "-", OnFilter);
                } else
                    put(Variation, 959, 314, 114, 89, "Tolerance", OnFilter);
            }
            for (int j = 0; j < 2; j++) {
                int x = 21 + j * 533;
                box(x, 417, 525, 204, j ? "ENV 2 / FILTER" : "ENV 1 / AMP", copper);
                put(StyleA + j, x + 106, 422, 86, 31, "-");
                bool sliders = styles[j] == 1;
                for (int k = 0; k < 4; k++)
                    put(A + j * 4 + k, x + 196 + (styles[j] ? 80 : 61) * k, sliders ? 424 : 458,
                        styles[j] ? 80 : 61, sliders ? 190 : 120,
                        StringArray{"Attack", "Decay", "Sustain", "Release"}[k]);
                if (!styles[j])
                    put(DReleaseA + j, x + 439, 479, 83, 77, "Tail");
            }
        }
        if (page == 1) {
            box(21, 113, 1058, 114, "OSCILLATOR BANK");
            put(Bank, 38, 148, 193, 67, "Model");
            if (!b)
                row(242, 141, 815, 81, {CoreA, CoreB, CoreC, RatioA, RatioB, Width, PwC});
            if (b == 1)
                row(242, 141, 815, 81, {RatioA, RatioB, Width, PwC, DFm});
            if (b == 2)
                row(242, 141, 815, 81, {JRange, Width, JPwm, JDepth, JSub});
            if (b == 4)
                row(242, 141, 815, 81, {RatioA, RatioB, ShapeA, ShapeB, DigMod});
            if (b == 3)
                row(242, 141, 815, 81, {RatioA, RatioB, Width, PTwo, Hard});
            box(21, 234, 1058, 114, "MIXER & MODULATION");
            if (!b)
                row(28, 264, 1042, 79, {SubForm, Color, SubSrc, Blend, Hard, FM, PWM, FilterFM});
            if (b == 1)
                row(28, 264, 1042, 79, {SubForm, Color, SubSrc, Blend});
            if (b == 4)
                row(28, 264, 1042, 79, {SubForm, Color, SubSrc, Blend});
            if (b == 2)
                row(28, 264, 1042, 79, {SubForm, Color, Blend});
            if (b == 3)
                row(28, 264, 1042, 79, {SubForm, Color, SubSrc, Blend, FM, PWM, FilterFM});
            box(21, 355, 1058, 114, "VOICE CHARACTER");
            row(28, 385, 1042, 79, {StyleA, StyleF, Follow, Drift, Variation, Spread, Pan});
            box(21, 476, 1058, 117, "VOICE & TIMING");
            row(28, 506, 1042, 81, {Retrig, EnvTiming, PairTune, PairPan});
        }
        chaos3 = value(Wave3) == 5;
        for (auto &scope : scopes)
            scope.setVisible(page == 2);
        if (page == 2) {
            box(21, 113, 1058, 96, "ARPEGGIATOR");
            row(180, 120, 887, 83, {Arp, Rate, Oct, Gate, Swing, Latch, Tempo, Sync}, OnArp);
            for (int j = 0; j < 4; ++j) {
                int y = 215 + j * 96;
                box(21, y, 1058, 90, j == 3 ? "ENV 3" : "LFO " + String(j + 1), sage);
                scopes[j].setBounds(115, y + 6, 74, 29);
                if (j < 2) {
                    put(Type1 + j, 29, y + 42, 183, 31, "-", OnL1 + j);
                    int kind = ltype[j], gate = OnL1 + j;
                    put(Delay1 + j, 216, y + 4, 137, 82, "Fade", gate);
                    put(LReset1 + j, 359, y + 4, 212, 82, "Reset", gate);
                    put(LPhase1 + j, 595, y + 4, 130, 82, "Phase", gate);
                    if (kind == 3) {
                        put(Detail1 + j, 740, y + 4, 156, 82, "Detail", gate);
                        put(Smooth1 + j, 904, y + 4, 156, 82, "Smooth", gate);
                    } else {
                        int extra = kind == 1 ? LSteps1 : kind == 2 ? LSlew1 : LWander1;
                        put(extra + j, 809, y + 4, 177, 82,
                            kind == 1   ? "Steps"
                            : kind == 2 ? "Lag time"
                                        : "Wander",
                            gate);
                    }
                } else if (j == 2) {
                    put(Wave3, 29, y + 42, 183, 31, "-");
                    put(Fade3, 216, y + 4, 137, 82, "Fade");
                    put(Reset3, 359, y + 4, 212, 82, "Reset");
                    put(Phase3, 595, y + 4, 130, 82, "Phase");
                    if (chaos3) {
                        put(Detail3, 728, y + 4, 107, 82, "Detail");
                        put(Smooth3, 835, y + 4, 107, 82, "Smooth");
                    }
                    timed(Rate3, Clock3, "3 SYNC", chaos3 ? 945 : 809, y + 4, chaos3 ? 111 : 177, 82);
                } else {
                    const int ids[] = {PitchAttack, PitchDecay, AuxSustain, AuxRelease, PitchCurve};
                    const char *labels[] = {"Attack", "Decay", "Sustain", "Release", "Curve"};
                    for (int k = 0; k < 5; ++k)
                        put(ids[k], 180 + k * 177, y + 4, 177, 82, labels[k]);
                }
            }
        }
        if (page == 3) {
            const char *from[] = {"ENV 1   AMP", "ENV 2   FILTER", "ENV 3   AUX", "LFO 1", "LFO 2", "LFO 3"};
            const int base[] = {Direct, Direct + 8, AuxDirect, Direct + 16, Direct + 24, ThirdDirect};
            power(OnDirect, 98, 113);
            for (int j = 0; j < 6; j++) {
                int y = 150 + j * 74;
                box(21, y, 1058, 70, from[j], sage);
                for (int k = 0; k < 8; k++)
                    put(base[j] + k, 160 + k * 114, y + 1, 112, 68, "-", OnDirect);
            }
        }
        if (page == 4) {
            for (int j = 0; j < 6; j++) {
                int x = 21 + (j % 2) * 533, y = 113 + (j / 2) * 127;
                box(x, y, 525, 120, "ROUTE " + String(j + 1), sage);
                row(x + 9, y + 29, 506, 87, {Matrix + j * 3, Matrix + j * 3 + 1, Matrix + j * 3 + 2}, OnMatrix);
            }
            box(21, 494, 1058, 99, "MATRIX");
            power(OnMatrix, 36, 539);
            put(CrossE, 472, 500, 156, 88);
        }
        maps.setVisible(page == 0);
        maps.setBounds(565, 576, 178, 36);

        lfoLink.setVisible(page == expressionPage);
        lfoLink.setBounds(34, 561, 160, 23);
        if (page == expressionPage) {
            // The two sources share the same destination order and knob centres.
            for (int j = 0; j < 2; ++j) {
                int x = 21 + 533 * j;
                int first = j ? KeyMap : VelocityMap;
                box(x, 113, 525, 143, j ? "KEY POSITION" : "NOTE VELOCITY");
                const char *targets[] = {"Level trim", "Cutoff", "Resonance", "Drive", "Pulse width", "Pan"};
                int width = f == 2 ? 65 : 74;
                put(j ? KeyPitch : VelocityPitch, x + 3, 157, width, 96, "Pitch");
                for (int k = 0; k < 6; ++k)
                    put(first + k, x + 3 + width * (k + 1), 157, width, 96, targets[k]);
                if (f == 2 && !j)
                    put(PVel, x + 458, 157, 65, 96, "P cutoff", OnFilter);
                for (int env = 0; env < 2; ++env) {
                    int y = 263 + 106 * env;
                    box(x, y, 525, 99, env ? "FILTER ENV" : "AMP ENV");
                    for (int stage = 0; stage < 4; ++stage)
                        put(first + 6 + env * 4 + stage, x + 98 + stage * 70, y + 2, 70, 95,
                            StringArray{"Attack", "Decay", "Sustain", "Release"}[stage]);
                    if (!j)
                        put(env ? FilterVel : Vel, x + 378, y + 2, styles[env] == 2 ? 72 : 140, 95,
                            env                ? "Env depth"
                            : styles[env] == 2 ? "Amp sens"
                                               : "Amp sensitivity");
                    if (j && env)
                        put(FilterKey, x + 378, y + 2, styles[env] == 1 ? 72 : 140, 95, "Env speed");
                    if (j && styles[env] == 1)
                        put(JKeyA + env, x + (env ? 450 : 378), y + 2, env ? 72 : 140, 95, "J speed");
                    if (!j && styles[env] == 2)
                        put(PVelA + env, x + 450, y + 2, 72, 95, "P depth");
                }
            }
            box(21, 475, 525, 118, "AFTERTOUCH");
            box(554, 475, 525, 118, "MOD WHEEL  /  BEND");
            put(MpeZone, 564, 562, 158, 28, "-");
            put(PressurePitch, 195, 486, 69, 100, "Pitch");
            put(Touch, 264, 486, 69, 100, "Vibrato");
            put(PressureCut, 333, 486, 69, 100, "Cutoff");
            put(PressureLevel, 402, 486, 69, 100, "Amp level");
            put(Vib, 471, 486, 69, 100, "Base vib");
            put(WheelPitch, 728, 486, 69, 100, "Pitch");
            put(WheelVib, 797, 486, 69, 100, "Vibrato");
            put(WheelCut, 866, 486, 69, 100, "Cutoff");
            put(AddDepth, 935, 486, 69, 100, "Env + wheel");
            put(Bend, 1004, 486, 69, 100, "Bend range");
            routes[0].setBounds(183, 134, 154, 21);
            routes[1].setBounds(34, 539, 167, 22);
            routes[2].setBounds(567, 539, 167, 22);
            routes[3].setBounds(903, 119, 165, 26);
        }
        if (page == 7) {
            box(21, 113, 1058, 149, "VOICE CARDS");
            row(34, 151, 1032, 101, {StackMode, PairTune, PairPan, Scatter, Wander, PhaseLock});
            box(21, 270, 525, 156, "D FILTER", sage);
            put(Cascade, 32, 310, 168, 105, "Circuit");
            put(DSlope, 200, 310, 168, 105, "Slope");
            put(Grit, 368, 310, 168, 105, "Roughness");
            box(554, 270, 525, 156, "ANALOG CHARACTER", sage);
            row(565, 310, 504, 105, {Drift, Variation, Spread, Pan});
            box(21, 434, 525, 159, "FILTER ENV SQUARED   /   CUTOFF");
            row(35, 475, 496, 106, {SquareDepth, LagTime});
            box(554, 434, 525, 159, "VCA");
            put(EnvGain, 698, 475, 235, 106, "Filter env to amp");
        }
        if (page == 8) {
            box(21, 113, 1058, 86, "VOICE PATH", sage);
            box(21, 207, 1058, 180, "MIXER");
            put(Mixer, 36, 256, 215, 74, "Circuit");
            put(Trim, 264, 246, 148, 125);
            put(Blend, 415, 246, 148, 125, "A / B");
            if (m == 1)
                put(JHP, 568, 260, 141, 88);
            else if (m != 3)
                put(m == 0   ? Loop
                    : m == 2 ? PSat
                             : BusAmount,
                    568, 246, 148, 125,
                    m == 0   ? "D feedback"
                    : m == 2 ? "VCA color"
                    : m == 4 ? "Tube drive"
                    : m == 5 ? "Ring mix"
                             : "Fold");
            put(Sub, 732, 246, 160, 125, "Sub", OnSub);
            power(OnSub, 781, 211);
            put(Noise, 901, 246, 160, 125, "Noise", OnNoise);
            power(OnNoise, 950, 211);
            box(21, 395, 1058, 198, "HPF / FEEDBACK", sage);
            put(HPMode, 36, 453, 215, 76, "Routing");
            if (shownHP == 1)
                put(ReturnGain, 270, 427, 190, 154, "Feedback");
            if (shownHP >= 2) {
                put(HPCut, 270, 427, 190, 154, "Cutoff");
                put(HPPeak, 468, 427, 190, 154);
                put(HPEnv, 666, 427, 190, 154, "Filter env");
                if (shownHP == 4)
                    put(HPRev, 870, 451, 177, 80);
            }
        }
        if (page == 9) {
            int k = spacePage;
            box(21, 113, 1058, 59, "SPACE", sage);
            spaceSelect.setBounds(118, 127, 188, 31);
            program.setBounds(318, 127, 234, 31);
            put(EchoEngine + k, 690, 127, 194, 31, "-");
            power(OnEcho + k, 912, 126, 137, 33);
            const int order[] = {0,  1,  2,  3,  10, 11, 12, 31, 4,  5,  6,  7,  8,  9,  22, 23,
                                 16, 17, 18, 19, 20, 21, 13, 14, 24, 25, 26, 27, 28, 29, 30, 15};
            for (int r = 0; r < 4; r++) {
                int y = 179 + 104 * r;
                box(21, y, 1058, 99, "", r % 2 ? sage : copper);
                for (int j = 0; j < 8; j++) {
                    int n = order[r * 8 + j], id = k ? MoonHallIIIds[n] : TideEchoIIIds[n];
                    if (n == 21) {
                        timed(id, TideModSync + k, "MOD SYNC", 29 + j * 130, y + 4, 128, 91, OnEcho + k);
                        continue;
                    }
                    if (n == 12 || n == 14 || n == 15) {
                        syncButton(id,
                                   n == 12   ? (k ? "PRE SYNC" : "TIME SYNC")
                                   : n == 14 ? "HOLD SYNC"
                                             : "PULSE SYNC",
                                   29 + j * 130, y + 4, 128);
                        put(id, 29 + j * 130, y + 24, 128, 71, "-", OnEcho + k);
                        continue;
                    }
                    put(id, 29 + j * 130, y + 4, 128, 91,
                        id == Damp ? "Damping"
                        : k        ? MoonHallIILabels[n]
                                   : TideEchoIILabels[n],
                        OnEcho + k);
                }
            }
        }
        if (page == 5) {
            const char *section[] = {"DISTORTION",
                                     "EQUALIZER",
                                     "COMPRESSOR",
                                     "CHORUS",
                                     "PHASER",
                                     "DELAY",
                                     value(EchoEngine) ? "TIDEECHO II" : "TAPE ECHO",
                                     value(VerbEngine) ? "MOONHALL II" : "REVERB",
                                     "MASTER"};
            int start[] = {Dirt, Low, Thresh, Chorus, Phase, Delay, Echo, Verb, HP, Bypass};
            box(21, 113, 1058, 155, section[0]);
            power(OnDirt, 1005, 120);
            const char *shapeLabel[] = {"",          "Ceiling cut", "Ceiling cut", "Density",
                                        "Asymmetry", "Gate",        "Hold",        "Folds"};
            const bool crush = shownDirt == 6;
            int ids[] = {DirtHP,  Dirt,    crush ? CrushBits : DirtBias, crush ? CrushHold : DirtShape, Tone,
                         DirtMix, DirtTrim};
            const char *labels[] = {"Low cut", "Drive", crush ? "Bits" : "Bias", shapeLabel[shownDirt], "Tone",
                                    "Mix",     "Trim"};
            int slot = 0, spacing = 1036 / (shownDirt ? 7 : 5);
            for (int k = 0; k < 7; k++) {
                if (!shownDirt && (k == 2 || k == 3))
                    continue;
                put(ids[k], 32 + slot++ * spacing, 153, spacing, 106, labels[k], OnDirt);
            }
            for (int j = 1; j < 9; j++) {
                int col = (j - 1) % 4;
                int x = 21 + col * 266, y = 275 + ((j - 1) / 4) * 162;
                int width = 259;
                if (j == 3)
                    width -= 44;
                if (j == 4) {
                    x -= 44;
                    width += 44;
                }
                if (j == 5)
                    width += 38;
                if (j == 6 || j == 7)
                    x += 38;
                if (j == 8) {
                    x += 38;
                    width -= 38;
                }
                box(x, y, width, 155, section[j]);
                power(OnDirt + j, x + width - 70, y + 7);
                if (j == 3) {
                    put(ChorusModel, x + 4, y + 38, width - 8, 28, "-", OnChorus);
                    bool fixed = shownChorus >= 1 && shownChorus <= 3;
                    int pitch = (width - 6) / 3;
                    put(Chorus, x + 3, y + 69, pitch, 84, "Mix", OnChorus);
                    int rx = x + 3 + pitch;
                    if (fixed && !value(ChorusSync)) {
                        syncButton(ChorusSync, "SYNC", rx, y + 69, pitch);
                    } else
                        timed(Speed, ChorusSync, "SYNC", rx, y + 69, pitch, 84, OnChorus);
                    put(fixed ? ChorusTone : Depth, x + 3 + 2 * pitch, y + 69, pitch, 84, fixed ? "Tone" : "Depth",
                        OnChorus);
                    continue;
                }
                int n = start[j + 1] - start[j], w = (width - 12) / n;
                if (j == 5) {
                    put(Delay, x + 5, y + 40, 93, 106, "Mix", OnDelay);
                    timed(ember::Time, DSync, "TIME SYNC", x + 98, y + 40, 93, 106, OnDelay);
                    put(Back, x + 191, y + 40, 93, 106, "Repeats", OnDelay);
                    continue;
                }
                if (j == 6 && !value(EchoEngine)) {
                    put(Echo, x + 3, y + 40, 46, 106, "Mix", OnEcho);
                    timed(Age, EchoSync, "Time Sync", x + 49, y + 40, 57, 106, OnEcho);
                    put(Regen, x + 106, y + 40, 50, 106, "Regen", OnEcho);
                    put(Wow, x + 156, y + 40, 45, 106, "Wow", OnEcho);
                    timed(WowRate, WowSync, "Wow Sync", x + 201, y + 40, 57, 106, OnEcho);
                    continue;
                }
                for (int i = 0; i < n; i++) {
                    int idx = start[j] + i;
                    if (j == 6 && value(EchoEngine))
                        idx = TideEchoIIIds[i == 3 ? 7 : i];
                    if (j == 7 && value(VerbEngine))
                        idx = MoonHallIIIds[i == 1 ? 2 : i == 2 ? 18 : i];
                    int clock = idx == Spin       ? PhaserSync
                                : idx == Pre      ? PreSync
                                : idx == TideTime ? TideEchoIIIds[12]
                                : idx == MoonPre  ? MoonHallIIIds[12]
                                                  : -1;
                    if (clock >= 0) {
                        timed(idx, clock, idx == Pre || idx == MoonPre ? "PRE SYNC" : "SYNC", x + 6 + i * w,
                              y + 40, w, 106, OnDirt + j);
                        continue;
                    }
                    put(idx, x + 6 + i * w, y + 40, w, 106,
                        idx == MoonDamp                                                               ? "Damp Hz"
                        : idx == Feed                                                                 ? "Fdbk"
                        : idx == Phase || idx == Chorus || idx == Verb || idx == Delay || idx == Echo ? "Mix"
                                                                                                      : "",
                        OnDirt + j);
                }
            }
        }
        // Keep the same attached controls in the performance strip on every page.
        for (int j = 0; j < 2; j++) {
            int y = 650 + j * 39;
            power(OnL1 + j, 26, y, 58, 29);
            chaosStrip[j].setVisible(ltype[j] == 3);
            chaosStrip[j].setBounds(91, y, 76, 30);
            if (ltype[j] != 3)
                put(Shape1 + 2 * j, 84, y, 84, 30, "-", OnL1 + j);
            timed(L1 + 2 * j, Clock1 + j, j ? "2 SYNC" : "1 SYNC", 245 + 65 * j, 634, 65, 95, OnL1 + j);
        }
        put(CrossL, 375, 638, 70, 91, "LFO mix");
        const char *names[] = {"Pitch", "Cutoff", "Amp", b == 4 ? "Shape" : "Width", "Pan"};
        extraPitch = pitchSlot || value(PitchDepth) || value(PitchEnv);
        pitchSelect.setVisible(extraPitch);
        if (extraPitch) {
            pitchSelect.setBounds(449, 629, 69, 20);
            pitchSelect.setButtonText(String("PITCH ") + String(pitchSlot + 1));
            const int depth[] = {MixPitch, PitchDepth, PitchEnv};
            const int source[] = {PitchRoute, PitchSource, PitchCRoute};
            put(depth[pitchSlot], 450, 649, 67, 59, "-");
            put(source[pitchSlot], 450, 708, 67, 30, "-");
        }
        for (int i = extraPitch ? 1 : 0; i < 5; i++) {
            int x = 450 + 67 * i;
            put(MixPitch + i, x, 630, 67, 78, names[i]);
            put(PitchRoute + i, x, 708, 67, 30, "-");
        }
        put(Mode, 788, 630, 102, 51, "Voice");
        put(NotePriority, 788, 684, 102, 51, "Priority");
        put(MonoTrigger, 891, 630, 109, 51, "Mono env");
        put(GlideMode, 891, 684, 109, 51, "Glide mode");
        put(Glide, 1000, 638, 74, 91, "Glide");
    }
    void paint(Graphics &g) override {
        g.fillAll(Colour(0xff101011));
        g.drawImage(panel, getLocalBounds().toFloat(), RectanglePlacement::stretchToFit);
        g.drawImage(metal, 20, 0, 1060, 740, 0, 0, metal.getWidth(), metal.getHeight());
        g.setColour(Colour(0x3d0d1013));
        g.fillRect(20, 108, 1060, 632);
        g.setColour(Colour(0x8508090a));
        g.fillRect(20, 73, 1060, 35);
        for (int y : {72, 107}) {
            g.setColour(Colour(0xff070707));
            g.drawHorizontalLine(y, 20, 1080);
            g.setColour(Colour(0x42ffffff));
            g.drawHorizontalLine(y + 1, 20, 1080);
        }
        // Recessed smoked glass with a narrow polished lower lip.
        g.setColour(Colour(0xff757879));
        g.fillRoundedRectangle(171, 9, 519, 57, 4);
        g.setColour(Colour(0xff050607));
        g.fillRoundedRectangle(171, 8, 519, 57, 4);
        ColourGradient glass(Colour(0xff172325), 0, 10, Colour(0xff071010), 0, 62, false);
        glass.addColour(.48, Colour(0xff0b1617));
        glass.addColour(.5, Colour(0xff060f0f));
        g.setGradientFill(glass);
        g.fillRoundedRectangle(174, 11, 513, 51, 2);
        g.setColour(phosphor.withAlpha(.25f));
        g.drawVerticalLine(409, 17, 56);
        g.setColour(phosphor.withAlpha(.8f));
        g.setFont(digits(10.8f));
        g.drawFittedText(programCaption, 205, 14, 167, 15, Justification::centred, 1);
        g.setFont(silk(10.2f, .12f));
        g.setColour(cream);

        g.drawText("FUNCTION", 823, 8, 115, 17, Justification::centred);

        for (int id : {expressionPage, 2, 5, 10}) {
            int x = tabs[id].getX();
            g.setColour(Colour(0x99090909));
            g.drawVerticalLine(x, 77, 103);
            g.setColour(Colour(0x30ffffff));
            g.drawVerticalLine(x + 1, 77, 103);
        }
        auto text = [&](String str, int x, int y, int w, int h, float size, Colour color, bool center = true) {
            g.setColour(color);
            g.setFont(silk(size * .88f, size > 13 ? .025f : .06f));
            g.drawText(str, x, y, w, h, center ? Justification::centred : Justification::centredLeft);
        };
        g.setColour(copper);
        for (int i = 0; i < 3; i++) {
            Path p;
            float x = 30 + i * 10;
            p.startNewSubPath(x, 45);
            p.lineTo(x + 6, 29);
            p.lineTo(x + 15, 18);
            p.lineTo(x + 9, 34);
            p.closeSubPath();
            g.fillPath(p);
        }
        g.setFont(Font(FontOptions("Avenir Next", "Heavy Italic", 25.f)).withExtraKerningFactor(.055f));
        g.setColour(cream);
        g.drawFittedText("EMBER", 65, 16, 100, 30, Justification::centred, 1);
        g.setFont(silk(10.2f, .22f));
        g.drawFittedText("COPPER SOUND", 30, 46, 136, 14, Justification::centred, 1);
        g.setColour(Colour(0x46000000));
        g.fillRect(21, 626, 1058, 114);
        g.setColour(Colour(0xff080808));
        g.drawHorizontalLine(625, 21, 1079);
        g.setColour(Colour(0x77aba39b));
        g.drawHorizontalLine(626, 21, 1079);
        g.drawVerticalLine(447, 633, 733);
        g.drawVerticalLine(785, 633, 733);
        g.setColour(copper);
        g.fillRect(378, 627, 64, 2);
        text("LFO  /  WAVEFORM", 28, 627, 139, 21, 12, cream);
        text("LFO OUT", 169, 627, 74, 21, 12, cream);
        for (auto &card : plates) {
            // Printed section rules on a continuous faceplate.
            int x = card.x + 12, y = card.y + 20;
            if (card.x > 21) {
                g.setColour(Colour(0x77918b80));
                g.drawVerticalLine(card.x - 4, card.y + 6, card.y + card.h - 5);
            }
            if (card.y > 113) {
                g.setColour(Colour(0x89918b80));
                g.drawHorizontalLine(card.y - 4, card.x + 7, card.x + card.w - 7);
            }
            if (card.text.isNotEmpty()) {
                g.setFont(panelHeading());
                g.setColour(cream);
                g.drawFittedText(card.text, x, y - 12, card.w - 18, 24, Justification::centredLeft, 1);
                int end = x + roundToInt(GlyphArrangement::getStringWidth(g.getCurrentFont(), card.text));
                g.setColour(copper);
                g.fillRect(x, y + 9, std::min(card.w - 24, end - x), 1);
            }
            if (!page && card.y == 113) {
                float x = card.x + card.w - 11, y = card.y + card.h - 11;
                g.setColour(Colours::black);
                g.fillEllipse(x - 4, y - 3, 8, 8);
                g.setGradientFill(
                    ColourGradient(Colour(0xffadaba1), x - 1, y - 4, Colour(0xff262626), x + 1, y + 4, false));
                g.fillEllipse(x - 3.6f, y - 3.6f, 7.2f, 7.2f);
                g.setColour(ink);
                g.drawLine(x - 2, y + 2, x + 2, y - 2, 1.4f);
            }
        }
        auto display = [&](Path &path, int x, int y, int w, int h, Colour col) {
            g.setColour(Colour(0xff0c0e0f));
            g.fillRoundedRectangle(x, y, w, h, 4);
            for (int i = 1; i < 8; i++) {
                g.setColour(col.withAlpha(.055f));
                g.drawVerticalLine(x + i * w / 8, y, y + h);
            }
            for (float width : {9.f, 5.f, 2.f}) {
                g.setColour(col.withAlpha(width == 2 ? 1.f : .09f));
                g.strokePath(path, PathStrokeType(width, PathStrokeType::curved, PathStrokeType::rounded));
            }
        };
        if (!page) {
            int b = shownBank;
            auto line = [&](int x, int y, int w, int h) {
                g.setColour(Colour(0xff514e50));
                g.fillRect(x, y, w, h);
            };

            if (b != 2) {
                for (int j = 0; j < (b >= 3 ? 2 : 3); ++j) {
                    int y = 155 + 84 * j;
                    text("OSC " + String::charToString('A' + j), 31, y + 8, 53, 19, 12, cream);
                    text("WAVE", 109, y + 8, 60, 19, 11.5f, cream);
                    // A small waveform legend above the waveform selector.
                    int core = b == 3 ? 2 : b == 1 ? 0 : int(value(CoreA + j));
                    if (core == 3)
                        core = int(value(CoreA));
                    Path glyph;
                    DigitalOsc preview;
                    for (int k = 0; k <= 48; ++k) {
                        float phase = wrap(.001f + 1.998f * k / 48);
                        float a = b == 4 ? preview.tick(value(DigA + j), phase, .001f, value(ShapeA + j))
                                         : source(core,
                                                  int(value(j == 0   ? WaveA
                                                            : j == 1 ? WaveB
                                                                     : WaveC)),
                                                  phase, .00001f, value(j == 2 ? PwC : Width), 0);
                        float cy = y + 17 - 5 * clamp(a, -1.2f, 1.2f);
                        if (!k)
                            glyph.startNewSubPath(167, cy);
                        else
                            glyph.lineTo(167 + .5f * k, cy);
                    }
                    g.setColour(enabled(OnA + j) ? cream : Colours::grey);
                    g.strokePath(glyph, PathStrokeType(1.4f));
                    if (j < 2)
                        line(34, y + 82, 458, 1);
                }
            } else {
                for (int j = 0; j < 2; ++j) {
                    int y = 170 + j * 92;
                    Path wave;
                    wave.startNewSubPath(57, y + 10);
                    if (j) {
                        wave.lineTo(57, y);
                        wave.lineTo(70, y);
                        wave.lineTo(70, y + 10);
                    } else
                        wave.lineTo(70, y);
                    wave.lineTo(70, y + 10);
                    wave.lineTo(83, j ? y + 10 : y);
                    g.setColour(cream);
                    g.strokePath(wave, PathStrokeType(1.5f));
                }
            }
            if (!shownFilter && circuit)
                text("DRIVE", 760, 356, 39, 22, 12, cream);
            for (int j = 0; j < 2; j++) {
                int x = 35 + 533 * j;
                auto norm = [&](int k) { return synth.state.getParameter(idFor(A + 4 * j + k))->getValue(); };
                int style = styles[j], link = style ? 0 : int(value(DReleaseA + j));
                float attack = value(A + 4 * j), decay = value(D + 4 * j),
                      release = link == 2   ? .012f
                                : link == 1 ? decay
                                            : value(R + 4 * j);
                float sustain = norm(2);
                bool calibrated = value(EnvTiming);
                if (!calibrated)
                    sustain = style == 1   ? sustain * sustain
                              : style == 2 ? sustain * (1.3f - .3f * sustain)
                                           : sustain;
                float scale = 108.f / (attack + decay + release);
                float peak = x + 16 + attack * scale, knee = peak + 10 + decay * scale, rest = knee + 27;
                Path env;
                constexpr float baseline = 560, height = 92;
                env.startNewSubPath(x + 6, baseline);
                auto drawStage = [&](int stage, float from, float to, float low, float high) {
                    for (int n = 1; n <= 48; n++) {
                        float t = n / 48.f, k = Envelope::curve(stage, style, t);
                        if (!calibrated && stage != 1)
                            k = std::exp(-(stage == 2 ? 3.f : 6.f) * t);
                        env.lineTo(from + t * (to - from), baseline - height * (low + (high - low) * k));
                    }
                };
                drawStage(1, x + 6, peak, 0, 1);
                drawStage(2, peak, knee, sustain, 1);
                env.lineTo(rest, baseline - height * sustain);
                drawStage(0, rest, x + 171, 0, sustain);
                display(env, x, 459, 177, 110, phosphor);
            }
        }
        if (page == expressionPage) {
            for (int x : {396, 929}) {
                g.setColour(Colour(0x77918b80));
                if (x == 396 || styles[0] == 1)
                    g.drawVerticalLine(x, 271, 355);
                g.drawVerticalLine(x, 377, 461);
            }
            for (int y : {293, 399}) {
                text("Velocity", 33, y, 85, 21, 12, Colour(0xffc9c4ba), false);
                text("Key position", 566, y, 85, 21, 12, Colour(0xffc9c4ba), false);
            }
            if (styles[0] != 1) {
                text("Center", 945, 289, 117, 21, 12, cream);
                text("MIDI 60", 945, 310, 117, 21, 13, copper);
            }
            text("Center 64", 177, routes[0].isVisible() ? 114 : 119, 140, 21, 12, cream, false);
            text("Center MIDI 60", 708, 119, 151, 26, 12, cream, false);
            for (int k = 0; k < 3; ++k) {
                auto pos = meterOrigin(k);
                int x = pos.x, y = pos.y;
                for (int n = 0; n < 22; ++n) {
                    g.setColour(meters[k] * 22 > 127 * n ? copper : Colour(0xff101011));
                    g.fillRect(x + 6 * n, y, 4, 10);
                }
                g.setFont(digits(13));
                g.setColour(copper);
                g.drawText(String(meters[k]), x + 132, y - 4, 35, 18, Justification::centredRight);
            }
        }
        if (page == 8) {
            String flow = controls[Bank].choice.getText() + "    >    " + controls[Mixer].choice.getText();
            if (shownHP >= 3)
                flow += shownHP == 4 ? "    >    Bite HPF" : "    >    HPF";
            flow += "    >    " + (enabled(OnFilter) ? String(shownFilter == 0 ? (circuit ? "Cascade" : "Ladder")
                                                                               : controls[Model].choice.getText())
                                                     : String("Filter off"));
            if (shownHP == 2)
                flow += "    >    HPF";
            flow += "    >    Amp";
            text(flow, 38, 145, 1025, 42, 19, cream);
            if (!shownHP)
                text("Select a high-pass filter or feed the output back into the mixer.", 290, 454, 740, 66, 17,
                     cream);
            if (shownHP == 1)
                text("Filter output returns to the mixer before saturation.", 469, 451, 572, 72, 17, cream);
        }
        if (page == 9) {
            text("ENGINE", 575, 126, 107, 32, 14, cream);
        }
        if (page == 5 && shownChorus >= 1 && shownChorus <= 3 && !value(ChorusSync)) {
            const char *rates[] = {"0.51 Hz", "0.86 Hz", "9.75 Hz"};
            text(rates[shownChorus - 1], 625, 378, 69, 23, 12, cream);
        }
        if (page == 3) {
            text("DIRECT", 26, 115, 67, 24, 14, cream, false);
            for (int k = 0; k < 8; ++k)
                text(String(specs[Direct + k].name).toUpperCase(), 160 + 114 * k, 115, 112, 24, 12, cream);
        }
        if (page == 2) {
            text(enabled(OnArp) ? "ARP ON" : "ARP OFF", 33, 153, 120, 24, 13, enabled(OnArp) ? phosphor : cream,
                 false);
            text("AUXILIARY", 33, 547, 130, 24, 12, cream, false);
        }
        const char *hints[] = {
            "Choose a source below each modulation dial. Edit ENV 3 and LFO 3 on LFO / ENV.",
            "Set oscillator tuning here. Use Pitch above the keyboard for modulation depth.",
            "Sync follows the selected clock. Chaos adds smooth drift. Detail adds faster movement.",
            "Each row sends one source to eight destinations. Center a dial to remove that connection.",
            "Choose a source and target, then turn Amount. LFO mix uses the blend knob above the keyboard.",
            "Press Sync to switch between free timing and beat divisions. Set host or internal tempo on ARP / "
            "SEQ.",
            "Positive sustain raises the held level. Positive attack, decay and release lengthen those stages. "
            "Double-click a mapping to reset.",
            "Pair uses two of 12 voices per key. Select a D filter on Sound to use the Cascade circuit. Adjust "
            "velocity and aftertouch on Expression.",
            "Pre and Bite feed the main filter. Post follows it. Feedback works with every mixer. Start with a "
            "low return.",
            "Loading an FX preset activates its engine and the FX rack. Free sync uses the time dial. Echo feeds "
            "reverb.",
            "Double-click a sound to load it. Save creates a user copy. Import loads a portable .ember "
            "preset.",
            "Draw notes  /  Click again for rest  /  Shift ties  /  Scroll to move view  /  Drag LEN for loop "
            "size  /  Shift-drag for fine edits"};
        auto help = page == expressionPage ? expressionHelp(hoverParam) : String();
        if (page)
            text(
                help.isNotEmpty() ? help
                : page == 11 && grid.focusRow >= LaneA
                    ? "Draw modulation above or below zero. Use - / + under Target for an independent loop. Click "
                      "its length to relink."
                : page == expressionPage && value(MpeZone)
                    ? "MPE uses member pressure, pitch bend and CC74 for cutoff. Match the zone and bend range to "
                      "your controller."
                : page == 5 && !enabled(Bypass)
                    ? "FX rack is off. Click FX OFF above or turn on an effect to hear the rack."
                : page == 9 && !value(EchoEngine + spacePage)
                    ? "Classic is selected. Use Effects for Classic controls or select a Soundings II engine here."
                    : String(hints[page]),
                22, 596, 1056, 27, 13, Colour(0xffbab6ad));
    }
};
AudioProcessorEditor *Instrument::createEditor() {
    return new Editor(*this);
}
AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
    return new Instrument();
}
