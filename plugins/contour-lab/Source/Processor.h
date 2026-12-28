#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <bitset>

class ContourProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int laneCount = 6;
    static constexpr int repeatLane = 5;
    static constexpr int pointCount = 17;
    static constexpr uint32_t allPoints = (1u << pointCount) - 1u;
    static constexpr uint32_t endpoints = 1u | (1u << (pointCount - 1));
    struct Curve
    {
        std::array<float, pointCount> values {};
        uint32_t points = allPoints;
    };
    inline static const std::array<const char*, laneCount> laneNames { "Volume", "Filter", "Pan", "Drive", "MIDI CC", "Repeat" };
    inline static const std::array<double, 9> lengths { 0.25, 0.5, 0.75, 1.0, 2.0, 4.0, 8.0, 16.0, 1.0 / 3.0 };
    inline static const std::array<const char*, 12> shapeNames {
        "Flat", "Sine", "Ramp up", "Ramp down", "Triangle", "Pulse", "Duck", "Stutter", "Swing", "Steps", "Three Chops", "Repeat Tail"
    };

    ContourProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    void reset() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Contour Lab"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    static juce::String laneParameter(int lane, const char* name);
    static Curve makeShape(int);
    static juce::StringArray factoryNames();
    void loadFactory(int);
    static float sampleCurve(const Curve&, double phase, int interpolation);
    Curve getCurve(int lane) const;
    void setCurve(int lane, const Curve&);
    float getPhase(int lane) const { return phases[size_t(lane)].load(std::memory_order_relaxed); }
    float value(const juce::String& id) const { return parameters.getRawParameterValue(id)->load(); }
    bool readPreset(const void*, int);
    bool isLaneActive(int lane) const;

    juce::AudioProcessorValueTreeState parameters;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void resetMidi();
    void resetRepeat();

    using Atomic = std::atomic<float>;
    struct LaneParameters { Atomic* depth; Atomic* rate; Atomic* interpolation; Atomic* enabled; };
    std::array<LaneParameters, laneCount> laneParams {};
    std::array<std::array<Atomic, pointCount>, laneCount> curves {};
    std::array<std::atomic<uint32_t>, laneCount> curveMasks {};
    std::array<Atomic, laneCount> phases {};
    std::array<float, 4> smoothed {};
    std::array<std::bitset<128>, 16> held {};
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::dsp::FirstOrderTPTFilter<float> filterSlope;
    juce::MidiBuffer midiOutput;
    juce::AudioBuffer<float> repeatBuffer;
    int capturedSamples = 0, previousRepeatSample = -1, previousSliceSize = 0;
    float repeatMix = 0.0f, smoothedCutoff = 1.0f, smoothedFilterMix = 0.0f;
    double previousRepeatPeriod = 0.0;
    Atomic *mixParam, *modeParam, *inputChannelParam, *inputCCParam,
           *outputChannelParam, *outputCCParam, *sidechainParam, *filterModeParam, *resonanceParam, *filterStartParam, *filterEndParam;
    double sampleRateHz = 44100.0;
    double freeBeat = 0.0, noteBeat = 0.0;
    float smoothing = 1.0f, ccDepth = 1.0f, smoothedMix = 1.0f;
    int previousMode = -1, previousInputChannel = -1, previousInputCC = -1;
    int lastCC = -1, lastOutputChannel = 0, lastOutputCC = -1, ccCountdown = 0;
    bool noteStarted = false, wasPlaying = false;
};
