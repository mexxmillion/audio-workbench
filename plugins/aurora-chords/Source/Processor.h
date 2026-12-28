#pragma once

#include "Chords.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace aurora
{
class Processor final : public juce::AudioProcessor
{
public:
    Processor();
    const juce::String getName() const override { return "Aurora Chords"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return JucePlugin_IsMidiEffect != 0; }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void prepareToPlay (double sampleRate, int) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    std::unique_ptr<juce::XmlElement> makeState() const;
    bool restoreState (const juce::XmlElement*);

    Bank getBank() const;
    void setBank (const Bank&);
    Chord getPad (int index) const { return pads[static_cast<size_t> (index)].load(); }
    void setPad (int index, Chord chord) { pads[static_cast<size_t> (index)].store (chord); }

    void playFromEditor (int source, Chord chord, bool down);
    void stop() { stopRequested.store (true); }
    uint32_t getPlayingPads() const { return playingPads.load(); }

    std::atomic<int> key { 0 }, scale { 0 }, triggerBase { 36 }, strumMs { 0 };
    std::atomic<bool> latch { false };

private:
    static constexpr int midiSources = 16 * padCount;
    static constexpr int uiSources = padCount + paletteCount;
    struct Voice
    {
        Chord chord = 0;
        int channel = 0, pad = -1, nextNote = 0;
        juce::uint8 velocity = 0;
        int step = 0;
        int64_t nextTime = 0;
    };
    struct Command
    {
        int source;
        Chord chord;
        bool down;
    };

    template <class Sample>
    void render (juce::AudioBuffer<Sample>&, juce::MidiBuffer&, bool bypassed);
    int sampleOffset (int64_t time) const { return static_cast<int> (time - blockStart); }
    void advance (int64_t end);
    void begin (int source, int pad, int channel, Chord, juce::uint8 velocity, int64_t time);
    void end (Voice&, int sample);
    void handleMidi (const juce::MidiMessage&, int sample, bool bypassed);
    void flush (int sample, int channel = 0);
    void sound (int channel, int note, juce::uint8 velocity, int sample);
    void release (int channel, int note, int sample);
    void updatePlayingPads();

    std::array<std::atomic<Chord>, padCount> pads {};
    std::array<Voice, midiSources + uiSources> voices {};
    std::array<std::array<uint16_t, 128>, 16> sounding {};
    std::array<std::array<bool, 128>, 16> direct {};
    std::array<bool, 16> sustained {};
    std::array<Command, 256> commands {};
    juce::AbstractFifo fifo { static_cast<int> (commands.size()) };
    juce::MidiBuffer output;
    std::atomic<bool> stopRequested { false };
    std::atomic<uint32_t> playingPads { 0 };
    double rate = 44100.0;
    int64_t blockStart = 0;
    int currentTriggerBase = 36;
    bool currentLatch = false, wasPlaying = false, wasBypassed = false;
};
}
