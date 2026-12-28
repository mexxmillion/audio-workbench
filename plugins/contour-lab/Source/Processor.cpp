#include "Processor.h"
#include "Editor.h"
#include <cmath>

namespace
{
constexpr auto presetTag = "ContourLabState";
constexpr std::array<const char*, 22> presets {
    "Init", "Four on the Floor", "Tight Duck", "Offbeat Lift", "Sixteenth Gate",
    "Side to Side", "Wide Motion", "Filter Bloom", "Acid Steps", "Drive Pulse",
    "Keyed Chops", "CC Sweep",
    "Supersaw Gate", "Acid Climb", "Breakdown Lift", "Drop Stutter", "Triplet Roll",
    "Dusty Sampler", "Midnight Radio", "Tape Skip", "Lazy Chops", "Soft Vinyl"
};

juce::StringArray channels(bool omni)
{
    juce::StringArray result;
    if (omni)
        result.add("Omni");
    for (int channel = 1; channel <= 16; ++channel)
        result.add(juce::String(channel));
    return result;
}

double wrap(double value, double length)
{
    return value - std::floor(value / length) * length;
}
}

ContourProcessor::ContourProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withInput("Sidechain", juce::AudioChannelSet::stereo(), false)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, presetTag, layout())
{
    for (int lane = 0; lane < laneCount; ++lane)
    {
        laneParams[size_t(lane)] = { parameters.getRawParameterValue(laneParameter(lane, "depth")),
                                    parameters.getRawParameterValue(laneParameter(lane, "rate")),
                                    parameters.getRawParameterValue(laneParameter(lane, "interp")),
                                    parameters.getRawParameterValue(laneParameter(lane, "enabled")) };
        setCurve(lane, makeShape(lane == 0 ? 6 : lane == repeatLane ? 11 : 1));
        phases[size_t(lane)].store(0.0f, std::memory_order_relaxed);
    }
    mixParam = parameters.getRawParameterValue("mix");
    modeParam = parameters.getRawParameterValue("mode");
    inputChannelParam = parameters.getRawParameterValue("inChannel");
    inputCCParam = parameters.getRawParameterValue("inCC");
    outputChannelParam = parameters.getRawParameterValue("outChannel");
    outputCCParam = parameters.getRawParameterValue("outCC");
    sidechainParam = parameters.getRawParameterValue("sidechain");
    filterModeParam = parameters.getRawParameterValue("filterMode");
    resonanceParam = parameters.getRawParameterValue("resonance");
    filterStartParam = parameters.getRawParameterValue("filterStart");
    filterEndParam = parameters.getRawParameterValue("filterEnd");
}

juce::String ContourProcessor::laneParameter(int lane, const char* name)
{
    return "lane" + juce::String(lane) + "_" + name;
}

juce::AudioProcessorValueTreeState::ParameterLayout ContourProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout result;
    auto choice = [&result](const juce::String& id, const juce::String& name, const juce::StringArray& values, int initial, int version = 1)
    {
        result.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { id, version }, name, values, initial));
    };
    auto percent = [&result](const juce::String& id, const juce::String& name, float initial, int version = 1)
    {
        result.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { id, version }, name, juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f }, initial,
            juce::AudioParameterFloatAttributes().withLabel("%")));
    };
    auto cc = [&result](const char* id, const char* name, int initial)
    {
        result.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID { id, 1 }, name, 0, 119, initial));
    };

    percent("mix", "Mix", 100.0f);
    choice("mode", "Trigger", { "Transport", "Note Retrigger", "Note Gate", "CC Depth" }, 0);
    choice("inChannel", "MIDI Input Channel", channels(true), 0);
    cc("inCC", "MIDI Input CC", 1);
    choice("outChannel", "MIDI Output Channel", channels(false), 0);
    cc("outCC", "MIDI Output CC", 74);
    choice("sidechain", "Audio Source", { "Main Input", "Sidechain" }, 0);

    for (int lane = 0; lane < laneCount; ++lane)
    {
        const juce::String name(laneNames[size_t(lane)]);
        const int version = lane == repeatLane ? 2 : 1;
        percent(laneParameter(lane, "depth"), name + " Depth", lane == 0 ? 100.0f : 0.0f, version);
        juce::StringArray rates { "1/16", "1/8", "1/8 dotted", "1/4", "1/2", "4 beats", "8 beats", "16 beats" };
        if (lane == repeatLane)
            rates.add("1/8 triplet");
        choice(laneParameter(lane, "rate"), name + " Length", rates, 3, version);
        choice(laneParameter(lane, "interp"), name + " Interpolation", { "Linear", "Smooth", "Step" }, 0, version);
    }
    choice("filterMode", "Filter Type", { "LP12", "HP12", "Band-Pass", "LP18", "HP18" }, 0, 2);
    percent("resonance", "Filter Resonance", 0.0f, 2);
    auto addFrequency = [&result](const char* id, const char* name, float initial)
    {
        juce::NormalisableRange<float> range(20.0f, 20000.0f, 1.0f);
        range.setSkewForCentre(1000.0f);
        result.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { id, 2 }, name, range, initial,
                                                              juce::AudioParameterFloatAttributes().withLabel("Hz")));
    };
    addFrequency("filterStart", "Filter Start Frequency", 65.0f);
    addFrequency("filterEnd", "Filter End Frequency", 20000.0f);
    for (int lane = 0; lane < laneCount; ++lane)
        result.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { laneParameter(lane, "enabled"), 2 }, juce::String(laneNames[size_t(lane)]) + " Enabled", true));
    return result;
}

ContourProcessor::Curve ContourProcessor::makeShape(int shape)
{
    constexpr auto point = [](int i) { return 1u << i; };
    constexpr auto alternate = 0x15555u;
    constexpr std::array<uint32_t, 12> masks {
        endpoints, endpoints | point(4) | point(8) | point(12), endpoints, endpoints, endpoints | point(8),
        endpoints | point(8), endpoints | point(1) | point(6) | point(13),
        alternate, endpoints | point(3) | point(7) | point(12) | point(15), alternate,
        endpoints | point(2) | point(5) | point(7) | point(11) | point(13),
        endpoints | point(4) | point(10) | point(12)
    };
    Curve result {};
    result.points = masks[size_t(juce::jlimit(0, int(masks.size()) - 1, shape))];
    for (size_t i = 0; i < result.values.size(); ++i)
    {
        const auto x = float(i) / float(pointCount - 1);
        switch (shape)
        {
            case 1: result.values[i] = 0.5f - 0.5f * std::cos(x * juce::MathConstants<float>::twoPi); break;
            case 2: result.values[i] = x; break;
            case 3: result.values[i] = 1.0f - x; break;
            case 4: result.values[i] = 1.0f - std::abs(2.0f * x - 1.0f); break;
            case 5: result.values[i] = x < 0.5f ? 1.0f : 0.0f; break;
            case 6: result.values[i] = std::pow(juce::jlimit(0.0f, 1.0f, (x - 0.0625f) / 0.75f), 1.6f); break;
            case 7: result.values[i] = i % 4 < 2 ? 1.0f : 0.08f; break;
            case 8: result.values[i] = (i >= 3 && i < 7) || (i >= 12 && i < 15) ? 1.0f : 0.1f; break;
            case 9: result.values[i] = std::array<float, 8> { 0.25f, 0.62f, 0.43f, 0.85f, 0.31f, 0.7f, 0.5f, 1.0f }[(i / 2) % 8]; break;
            case 10: result.values[i] = i < 2 || (i >= 5 && i < 7) || (i >= 11 && i < 13) ? 1.0f : 0.05f; break;
            case 11: result.values[i] = i >= 4 && i < 12 ? 1.0f : 0.0f; break;
            default: result.values[i] = 0.5f; break;
        }
    }
    return result;
}

float ContourProcessor::sampleCurve(const Curve& curve, double phase, int interpolation)
{
    const auto position = float(juce::jlimit(0.0, 1.0, phase)) * float(pointCount - 1);
    const auto slot = int(position);
    if (slot == pointCount - 1)
        return curve.values.back();
    const uint32_t lowerMask = (1u << (slot + 1)) - 1u;
    const int left = juce::findHighestSetBit(curve.points & lowerMask);
    if (interpolation == 2)
        return curve.values[size_t(left)];
    const uint32_t upper = curve.points & ~lowerMask;
    const int right = juce::findHighestSetBit(upper & (0u - upper));
    auto t = (position - float(left)) / float(right - left);
    if (interpolation == 1)
        t = t * t * (3.0f - 2.0f * t);
    return curve.values[size_t(left)] + t * (curve.values[size_t(right)] - curve.values[size_t(left)]);
}

ContourProcessor::Curve ContourProcessor::getCurve(int lane) const
{
    Curve curve;
    curve.points = curveMasks[size_t(lane)].load(std::memory_order_acquire);
    for (size_t i = 0; i < curve.values.size(); ++i)
        curve.values[i] = curves[size_t(lane)][i].load(std::memory_order_relaxed);
    return curve;
}

void ContourProcessor::setCurve(int lane, const Curve& curve)
{
    for (size_t i = 0; i < curve.values.size(); ++i)
        curves[size_t(lane)][i].store(juce::jlimit(0.0f, 1.0f, curve.values[i]), std::memory_order_relaxed);
    curveMasks[size_t(lane)].store((curve.points & allPoints) | endpoints, std::memory_order_release);
}

bool ContourProcessor::isLaneActive(int lane) const
{
    const auto& settings = laneParams[size_t(lane)];
    return settings.enabled->load() > 0.5f && settings.depth->load() > 0.0f;
}

bool ContourProcessor::isBusesLayoutSupported(const BusesLayout& buses) const
{
    const auto mono = juce::AudioChannelSet::mono();
    const auto stereo = juce::AudioChannelSet::stereo();
    const auto out = buses.getMainOutputChannelSet();
    const auto in = buses.getMainInputChannelSet();
    const auto side = buses.getChannelSet(true, 1);
    return (out == mono || out == stereo) && (out == in || (in == mono && out == stereo))
        && (side.isDisabled() || side == mono || side == stereo);
}

void ContourProcessor::prepareToPlay(double rate, int maxBlock)
{
    sampleRateHz = rate;
    smoothing = 1.0f - std::exp(-1.0f / (0.0015f * float(rate)));
    const juce::dsp::ProcessSpec spec { rate, uint32_t(maxBlock), uint32_t(getMainBusNumOutputChannels()) };
    filter.prepare(spec);
    filterSlope.prepare(spec);
    repeatBuffer.setSize(2, int(rate * 2.0));
    midiOutput.ensureSize(size_t(64 + maxBlock / 8));
    reset();
}

void ContourProcessor::resetMidi()
{
    for (auto& channel : held)
        channel.reset();
    noteStarted = false;
    noteBeat = 0.0;
}

void ContourProcessor::resetRepeat()
{
    capturedSamples = 0;
    previousRepeatSample = -1;
    repeatMix = 0.0f;
}

void ContourProcessor::reset()
{
    resetMidi();
    filter.reset();
    filterSlope.reset();
    resetRepeat();
    freeBeat = 0.0;
    wasPlaying = false;
    ccDepth = 1.0f;
    smoothedMix = mixParam->load() * 0.01f;
    smoothedCutoff = 1.0f;
    smoothedFilterMix = 0.0f;
    smoothed = { 1.0f, 1.0f, 0.0f, 0.0f };
    lastCC = -1;
    ccCountdown = 0;
}

void ContourProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    auto output = getBusBuffer(buffer, false, 0);
    const int samples = output.getNumSamples();
    if (samples == 0)
        return;

    const auto side = getBusBuffer(buffer, true, 1);
    const bool useSidechain = sidechainParam->load() > 0.5f && side.getNumChannels() > 0;
    const auto input = getBusBuffer(buffer, true, 0);
    const auto& source = useSidechain ? side : input;
    const int numChannels = output.getNumChannels();
    const auto* sourceL = source.getReadPointer(0);
    const auto* sourceR = source.getReadPointer(juce::jmin(1, source.getNumChannels() - 1));
    auto* left = output.getWritePointer(0);
    auto* right = numChannels > 1 ? output.getWritePointer(1) : nullptr;

    double bpm = 120.0;
    bool playing = false;
    double hostBeat = freeBeat;
    bool hasHostBeat = false;
    if (auto* playhead = getPlayHead())
        if (const auto position = playhead->getPosition())
        {
            playing = position->getIsPlaying();
            if (const auto tempo = position->getBpm(); tempo && std::isfinite(*tempo) && *tempo > 0.0)
                bpm = *tempo;
            if (const auto ppq = position->getPpqPosition(); ppq && std::isfinite(*ppq))
            {
                hostBeat = *ppq;
                hasHostBeat = playing;
            }
        }
    const double beatStep = bpm / (60.0 * sampleRateHz);

    const int mode = int(modeParam->load());
    const int inChannel = int(inputChannelParam->load());
    const int inCC = int(inputCCParam->load());
    const int outChannel = int(outputChannelParam->load()) + 1;
    const int outCC = int(outputCCParam->load());
    const bool noteMode = mode == 1 || mode == 2;
    if (mode != previousMode || inChannel != previousInputChannel || wasPlaying != playing)
    {
        if (mode != previousMode || inChannel != previousInputChannel || wasPlaying)
            resetMidi();
        resetRepeat();
    }
    if (mode != previousMode || inChannel != previousInputChannel || inCC != previousInputCC)
        ccDepth = 1.0f;
    if (outChannel != lastOutputChannel || outCC != lastOutputCC || mode != previousMode)
    {
        lastCC = -1;
        ccCountdown = 0;
    }
    previousMode = mode;
    previousInputChannel = inChannel;
    previousInputCC = inCC;
    lastOutputChannel = outChannel;
    lastOutputCC = outCC;
    wasPlaying = playing;

    std::array<Curve, laneCount> blockCurves {};
    std::array<float, laneCount> depths {};
    std::array<double, laneCount> periods {}, transportPhases {}, phaseSteps {};
    std::array<int, laneCount> interpolations {};
    std::array<float, laneCount> displayPhases {};
    for (size_t lane = 0; lane < laneCount; ++lane)
    {
        blockCurves[lane] = getCurve(int(lane));
        depths[lane] = laneParams[lane].enabled->load() > 0.5f ? laneParams[lane].depth->load() * 0.01f : 0.0f;
        periods[lane] = lengths[size_t(laneParams[lane].rate->load())];
        interpolations[lane] = int(laneParams[lane].interpolation->load());
        transportPhases[lane] = wrap(hasHostBeat ? hostBeat : freeBeat, periods[lane]) / periods[lane];
        phaseSteps[lane] = beatStep / periods[lane];
    }
    const float mix = mixParam->load() * 0.01f;
    const float highCutoff = juce::jmin(20000.0f, float(sampleRateHz) * 0.45f);
    using FilterType = juce::dsp::StateVariableTPTFilterType;
    using SlopeType = juce::dsp::FirstOrderTPTFilterType;
    const int filterMode = int(filterModeParam->load());
    const bool highPass = filterMode == 1 || filterMode == 4;
    const bool bandPass = filterMode == 2;
    const bool steepSlope = filterMode >= 3;
    const float resonance = (steepSlope ? 1.0f : 0.70710678f) + 1.8f * resonanceParam->load() * 0.01f;
    filter.setType(highPass ? FilterType::highpass : bandPass ? FilterType::bandpass : FilterType::lowpass);
    filter.setResonance(resonance);
    filterSlope.setType(highPass ? SlopeType::highpass : SlopeType::lowpass);
    const float startHz = filterStartParam->load();
    const float endHz = filterEndParam->load();
    const bool fullRangeLowPass = filterMode == 0 && juce::approximatelyEqual(startHz, 65.0f)
                                                 && juce::approximatelyEqual(endHz, 20000.0f);
    const float startCutoff = juce::jmin(highCutoff, startHz);
    const auto cutoffRange = std::log(juce::jmin(highCutoff, endHz) / startCutoff);

    const bool repeatEnabled = depths[repeatLane] > 0.0f && repeatBuffer.getNumSamples() > 0;
    const double repeatPeriod = juce::jlimit(1.0, double(std::numeric_limits<int>::max() - 2), 1.0 / phaseSteps[repeatLane]);
    const int sliceSize = juce::jmin(repeatBuffer.getNumSamples(), juce::jmax(1, juce::roundToInt(repeatPeriod * 0.25)));
    const int edgeFade = juce::jmax(1, juce::jmin(sliceSize / 4, int(sampleRateHz * 0.002)));
    if (!repeatEnabled || sliceSize != previousSliceSize || std::abs(repeatPeriod - previousRepeatPeriod) > 0.5)
        resetRepeat();
    previousSliceSize = sliceSize;
    previousRepeatPeriod = repeatPeriod;
    auto* captureL = repeatBuffer.getWritePointer(0);
    auto* captureR = repeatBuffer.getWritePointer(1);
    const int ccInterval = juce::jmax(1, int(sampleRateHz / 100.0));
    bool anyHeld = std::any_of(held.begin(), held.end(), [](const auto& keys) { return keys.any(); });
    midiOutput.clear();
    auto event = midi.cbegin();

    for (int i = 0; i < samples; ++i)
    {
        while (event != midi.cend() && (*event).samplePosition <= i)
        {
            const auto data = *event++;
            if (data.numBytes != 3)
                continue;
            const auto status = data.data[0] & 0xf0;
            const int channel = (data.data[0] & 0xf) + 1;
            if (inChannel != 0 && channel != inChannel)
                continue;
            auto& keys = held[size_t(channel - 1)];
            const auto key = size_t(data.data[1] & 0x7f);
            const auto velocity = data.data[2] & 0x7f;
            if (noteMode && status == 0x90 && velocity != 0)
            {
                keys.set(key);
                anyHeld = true;
                noteBeat = 0.0;
                noteStarted = true;
                resetRepeat();
                if (lastCC < 0)
                    ccCountdown = 0;
            }
            else if ((noteMode && (status == 0x80 || status == 0x90))
                     || (status == 0xb0 && (key == 120 || key == 123)))
            {
                if (status == 0xb0)
                    keys.reset();
                else
                    keys.reset(key);
                anyHeld = std::any_of(held.begin(), held.end(), [](const auto& channelKeys) { return channelKeys.any(); });
            }
            else if (mode == 3 && status == 0xb0 && int(key) == inCC)
                ccDepth = float(velocity) / 127.0f;
        }

        const bool active = !noteMode || (noteStarted && (mode == 1 || anyHeld));
        const float depthScale = active ? (mode == 3 ? ccDepth : 1.0f) : 0.0f;
        std::array<float, laneCount> values {};
        double repeatPhase = 0.0;
        for (size_t lane = 0; lane < laneCount; ++lane)
        {
            const auto phase = noteMode ? wrap(noteBeat, periods[lane]) / periods[lane] : transportPhases[lane];
            if (lane == repeatLane)
                repeatPhase = phase;
            displayPhases[lane] = active ? float(phase) : 0.0f;
            values[lane] = sampleCurve(blockCurves[lane], phase, interpolations[lane]);
            transportPhases[lane] += phaseSteps[lane];
            if (transportPhases[lane] >= 1.0)
                transportPhases[lane] -= 1.0;
        }
        if (noteStarted)
            noteBeat = wrap(noteBeat + beatStep, 48.0);

        const std::array<float, 4> targets {
            1.0f + (values[0] - 1.0f) * depths[0] * depthScale,
            1.0f + (values[1] - 1.0f) * depths[1] * depthScale,
            (2.0f * values[2] - 1.0f) * depths[2] * depthScale,
            values[3] * depths[3] * depthScale
        };
        for (size_t lane = 0; lane < targets.size(); ++lane)
            smoothed[lane] += smoothing * (targets[lane] - smoothed[lane]);
        smoothedMix += smoothing * (mix - smoothedMix);

        const float dryLeft = right == nullptr && sourceL != sourceR ? 0.5f * (sourceL[i] + sourceR[i]) : sourceL[i];
        const float dryRight = sourceR[i];
        float wetLeft = dryLeft, wetRight = dryRight;
        if (repeatEnabled && active)
        {
            const int sample = juce::roundToInt(repeatPhase * repeatPeriod);
            if (sample < previousRepeatSample || sample > previousRepeatSample + 2)
                resetRepeat();
            previousRepeatSample = sample;

            if (sample < sliceSize && sample <= capturedSamples)
            {
                captureL[sample] = dryLeft;
                captureR[sample] = dryRight;
                capturedSamples = juce::jmax(capturedSamples, sample + 1);
            }
            else if (sample >= sliceSize && capturedSamples == sliceSize)
            {
                const int tap = sample % sliceSize;
                const float fade = juce::jmin(1.0f, float(juce::jmin(tap, sliceSize - 1 - tap)) / float(edgeFade));
                const float target = values[repeatLane] * depths[repeatLane] * depthScale;
                repeatMix += smoothing * (target - repeatMix);
                wetLeft += fade * repeatMix * (captureL[tap] - dryLeft);
                wetRight += fade * repeatMix * (captureR[tap] - dryRight);
            }
        }
        else if (previousRepeatSample >= 0)
            resetRepeat();

        smoothedCutoff += smoothing * (values[1] - smoothedCutoff);
        smoothedFilterMix += smoothing * (depths[1] * depthScale - smoothedFilterMix);
        const float filterPosition = fullRangeLowPass ? smoothed[1] : smoothedCutoff;
        const float cutoff = startCutoff * std::exp(cutoffRange * filterPosition);
        filter.setCutoffFrequency(cutoff);
        if (steepSlope)
            filterSlope.setCutoffFrequency(cutoff);
        const float drive = 1.0f + 8.0f * smoothed[3];
        const float filterBlend = fullRangeLowPass ? juce::jlimit(0.0f, 1.0f, (1.0f - smoothed[1]) * 16.0f)
                                                  : smoothedFilterMix;
        const auto process = [&](float dry, float inputSample, int channel, float pan)
        {
            const auto firstStage = filter.processSample(channel, inputSample);
            const auto filtered = steepSlope ? filterSlope.processSample(channel, firstStage)
                                            : bandPass ? firstStage / resonance : firstStage;
            const auto signal = inputSample + filterBlend * (filtered - inputSample);
            const auto saturated = std::tanh(drive * signal) / std::tanh(drive);
            const auto wet = (signal + smoothed[3] * (saturated - signal)) * smoothed[0] * pan;
            return dry + smoothedMix * (wet - dry);
        };
        left[i] = process(dryLeft, wetLeft, 0, right != nullptr ? std::sqrt(1.0f - juce::jmax(0.0f, smoothed[2])) : 1.0f);
        if (right != nullptr)
            right[i] = process(dryRight, wetRight, 1, std::sqrt(1.0f + juce::jmin(0.0f, smoothed[2])));

        if (depths[4] == 0.0f || !active)
        {
            lastCC = -1;
            ccCountdown = 0;
        }
        else if (--ccCountdown <= 0)
        {
            const int ccValue = juce::roundToInt(127.0f * values[4] * depths[4] * depthScale);
            if (ccValue != lastCC)
                midiOutput.addEvent(juce::MidiMessage::controllerEvent(outChannel, outCC, ccValue), i);
            lastCC = ccValue;
            ccCountdown = ccInterval;
        }
    }

    freeBeat = wrap((hasHostBeat ? hostBeat : freeBeat) + double(samples) * beatStep, 48.0);
    for (size_t lane = 0; lane < laneCount; ++lane)
        phases[lane].store(displayPhases[lane], std::memory_order_relaxed);
    midi.clear();
    midi.addEvents(midiOutput, 0, samples, 0);
}

juce::StringArray ContourProcessor::factoryNames()
{
    juce::StringArray names;
    for (const auto* name : presets)
        names.add(name);
    return names;
}

void ContourProcessor::loadFactory(int index)
{
    struct Setting
    {
        int lane = -1, shape = 1, length = 3, interpolation = 0;
        float depth = 0.0f;
    };
    struct Preset
    {
        Setting first {}, second {}, third {};
        int trigger = 0, filterType = 0;
        float resonance = 0.0f, startHz = 65.0f, endHz = 20000.0f;
    };
    const std::array<Preset, presets.size()> bank {{
        { { 0, 0, 3, 0, 0 } },
        { { 0, 6, 3, 0, 100 } },
        { { 0, 6, 1, 0, 88 } },
        { { 0, 5, 3, 2, 100 }, { 1, 6, 3, 1, 50 } },
        { { 0, 7, 5, 2, 100 } },
        { { 2, 1, 4, 1, 85 } },
        { { 2, 4, 6, 1, 100 }, { 1, 1, 6, 1, 45 } },
        { { 1, 2, 6, 1, 100 }, { 0, 2, 6, 1, 30 } },
        { { 1, 9, 5, 2, 100 }, { 3, 7, 5, 2, 52 } },
        { { 3, 1, 3, 1, 85 }, { 0, 8, 5, 2, 35 } },
        { { 0, 3, 1, 0, 100 }, { 1, 3, 1, 0, 65 }, {}, 2 },
        { { 4, 1, 5, 1, 100 } },

        { { 0, 7, 5, 2, 87 }, { 1, 2, 6, 1, 68 }, { 2, 1, 6, 1, 24 }, 0, 3, 24, 150, 9000 },
        { { 1, 9, 5, 2, 100 }, { 3, 0, 3, 0, 46 }, { 0, 6, 3, 0, 58 }, 0, 3, 48, 130, 4800 },
        { { 1, 2, 7, 1, 100 }, { 0, 6, 3, 0, 33 }, {}, 0, 4, 17, 55, 4800 },
        { { repeatLane, 11, 3, 2, 100 }, { 0, 7, 5, 2, 38 }, { 1, 2, 3, 1, 30 } },
        { { repeatLane, 11, 8, 2, 88 }, { 0, 10, 5, 2, 64 }, { 2, 4, 2, 1, 40 } },

        { { 1, 0, 6, 0, 86 }, { 3, 0, 6, 0, 70 }, {}, 0, 2, 7, 350, 3200 },
        { { 1, 1, 6, 1, 100 }, { 3, 0, 6, 0, 40 }, { 2, 1, 7, 1, 16 }, 0, 2, 32, 450, 2600 },
        { { repeatLane, 11, 4, 2, 72 }, { 1, 0, 6, 0, 74 }, { 3, 0, 6, 0, 55 }, 0, 2, 8, 300, 1400 },
        { { 0, 8, 5, 2, 72 }, { 1, 1, 6, 1, 76 }, { 3, 0, 5, 0, 42 }, 0, 2, 12, 650, 2800 },
        { { 1, 3, 7, 1, 68 }, { 3, 0, 6, 0, 42 }, { 2, 1, 7, 1, 12 }, 0, 0, 8, 3200, 7800 }
    }};
    if (!juce::isPositiveAndBelow(index, int(bank.size())))
        return;

    auto set = [this](const juce::String& id, float newValue)
    {
        auto* param = parameters.getParameter(id);
        const auto normal = param->convertTo0to1(newValue);
        if (!juce::approximatelyEqual(param->getValue(), normal))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost(normal);
            param->endChangeGesture();
        }
    };
    set("mix", 100.0f);
    const auto& preset = bank[size_t(index)];
    set("mode", float(preset.trigger));
    set("filterMode", float(preset.filterType));
    set("resonance", preset.resonance);
    set("filterStart", preset.startHz);
    set("filterEnd", preset.endHz);
    for (int lane = 0; lane < laneCount; ++lane)
    {
        Setting active { lane, 1, 3, 0, 0.0f };
        for (const auto& setting : { preset.first, preset.second, preset.third })
            if (setting.lane == lane)
                active = setting;
        auto curve = makeShape(active.shape);
        if (index == 3 && lane == 0)
        {
            for (size_t i = 0; i < curve.values.size(); ++i)
                curve.values[i] = i >= 8 ? 1.0f : 0.0f;
        }
        setCurve(lane, curve);
        set(laneParameter(lane, "enabled"), 1.0f);
        set(laneParameter(lane, "depth"), active.depth);
        set(laneParameter(lane, "rate"), float(active.length));
        set(laneParameter(lane, "interp"), float(active.interpolation));
    }
    updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
}

void ContourProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    auto state = parameters.copyState();
    state.setProperty("version", 2, nullptr);
    state.removeChild(state.getChildWithName("Curves"), nullptr);
    juce::ValueTree curveState("Curves");
    for (int lane = 0; lane < laneCount; ++lane)
    {
        const auto curve = getCurve(lane);
        juce::ValueTree laneState("Lane");
        laneState.setProperty("index", lane, nullptr);
        laneState.setProperty("points", int(curve.points), nullptr);
        for (size_t point = 0; point < curve.values.size(); ++point)
            laneState.setProperty("p" + juce::String(int(point)), double(curve.values[point]), nullptr);
        curveState.addChild(laneState, -1, nullptr);
    }
    state.addChild(curveState, -1, nullptr);
    copyXmlToBinary(*state.createXml(), destination);
}

bool ContourProcessor::readPreset(const void* data, int bytes)
{
    if (bytes <= 0 || bytes > 1024 * 1024)
        return false;
    auto xml = getXmlFromBinary(data, bytes);
    if (!xml || !xml->hasTagName(presetTag))
        return false;
    auto state = juce::ValueTree::fromXml(*xml);
    const int version = int(state.getProperty("version", 0));
    if (version != 1 && version != 2)
        return false;
    const int savedLanes = version == 1 ? 5 : laneCount;
    auto curveState = state.getChildWithName("Curves");
    if (curveState.getNumChildren() != savedLanes)
        return false;
    std::array<Curve, laneCount> saved {};
    saved[repeatLane] = makeShape(11);
    for (int lane = 0; lane < savedLanes; ++lane)
    {
        const auto laneState = curveState.getChild(lane);
        if (!laneState.hasType("Lane") || int(laneState.getProperty("index", -1)) != lane)
            return false;
        auto& curve = saved[size_t(lane)];
        curve.points = version == 1 ? allPoints : uint32_t(int(laneState.getProperty("points", 0)));
        if ((curve.points & endpoints) != endpoints || (curve.points & ~allPoints) != 0)
            return false;
        for (int point = 0; point < pointCount; ++point)
        {
            const auto name = "p" + juce::String(point);
            const auto value = laneState.getProperty(name, -1.0).toString().getDoubleValue();
            if (!std::isfinite(value) || value < 0.0 || value > 1.0)
                return false;
            curve.values[size_t(point)] = float(value);
        }
    }
    state.removeChild(curveState, nullptr);
    if (version == 1)
    {
        const auto addDefault = [&](const juce::String& id)
        {
            juce::ValueTree parameter("PARAM");
            const auto* existing = parameters.getParameter(id);
            parameter.setProperty("id", id, nullptr);
            parameter.setProperty("value", existing->convertFrom0to1(existing->getDefaultValue()), nullptr);
            state.addChild(parameter, -1, nullptr);
        };
        addDefault("filterMode");
        addDefault("resonance");
        addDefault("filterStart");
        addDefault("filterEnd");
        for (int lane = 0; lane < laneCount; ++lane)
            addDefault(laneParameter(lane, "enabled"));
        for (const auto* id : { "depth", "rate", "interp" })
            addDefault(laneParameter(repeatLane, id));
    }
    parameters.replaceState(state);
    for (int lane = 0; lane < laneCount; ++lane)
        setCurve(lane, saved[size_t(lane)]);
    return true;
}

void ContourProcessor::setStateInformation(const void* data, int bytes)
{
    readPreset(data, bytes);
}

juce::AudioProcessorEditor* ContourProcessor::createEditor() { return new ContourEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ContourProcessor(); }
