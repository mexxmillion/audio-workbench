#include "Processor.h"
#include "Editor.h"

namespace aurora
{
Processor::Processor()
    : AudioProcessor (JucePlugin_IsMidiEffect
                          ? BusesProperties()
                          : BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    const auto initialBank = factoryBank (0, 0);
    for (int index = 0; index < padCount; ++index)
        setPad (index, initialBank[static_cast<size_t> (index)]);
}

bool Processor::isBusesLayoutSupported (const BusesLayout& layout) const
{
    if (isMidiEffect())
        return layout.inputBuses.isEmpty() && layout.outputBuses.isEmpty();
    return layout.inputBuses.isEmpty() && (layout.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
                                          || layout.getMainOutputChannelSet() == juce::AudioChannelSet::mono());
}

void Processor::prepareToPlay (double sampleRate, int)
{
    rate = sampleRate;
    blockStart = 0;
    sounding = {};
    direct = {};
    sustained = {};
    voices = {};
    wasPlaying = false;
    wasBypassed = false;
    output.ensureSize (32 * 1024);
    playingPads.store (0);
}

void Processor::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    render (audio, midi, false);
}

void Processor::processBlockBypassed (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    render (audio, midi, true);
}

template <class Sample>
void Processor::render (juce::AudioBuffer<Sample>& audio, juce::MidiBuffer& midi, bool bypassed)
{
    audio.clear();
    const auto samples = audio.getNumSamples();
    if (samples == 0)
        return;

    output.clear();
    const auto newBase = triggerBase.load();
    const auto newLatch = latch.load();
    bool playing = false;
    if (auto* playhead = getPlayHead())
        if (auto position = playhead->getPosition())
            playing = position->getIsPlaying();

    const auto panic = stopRequested.exchange (false);
    if (panic || newBase != currentTriggerBase || newLatch != currentLatch
        || (wasPlaying && ! playing) || bypassed != wasBypassed)
        flush (0);
    currentTriggerBase = newBase;
    currentLatch = newLatch;
    wasPlaying = playing;
    wasBypassed = bypassed;

    const auto reading = fifo.read (fifo.getNumReady());
    reading.forEach ([&] (int index)
    {
        const auto& command = commands[static_cast<size_t> (index)];
        const auto source = midiSources + command.source;
        const auto pad = command.source < padCount ? command.source : -1;
        if (command.down && ! bypassed && ! panic)
            begin (source, pad, 1, command.chord, 98, blockStart);
        else if (! command.down && (pad < 0 || ! currentLatch))
            end (voices[static_cast<size_t> (source)], 0);
    });

    for (const auto event : midi)
    {
        const auto offset = juce::jlimit (0, samples - 1, event.samplePosition);
        advance (blockStart + offset);
        handleMidi (event.getMessage(), offset, bypassed);
    }
    advance (blockStart + samples);
    blockStart += samples;
    updatePlayingPads();

    midi.clear();
    midi.addEvents (output, 0, samples, 0);
}

void Processor::advance (int64_t endTime)
{
    struct PendingNote
    {
        int64_t time;
        int channel;
        int note;
        juce::uint8 velocity;
    };
    std::array<PendingNote, (midiSources + uiSources) * maxNotes> due;
    auto next = due.begin();
    for (auto& voice : voices)
        while (voice.nextNote < noteCount (voice.chord) && voice.nextTime < endTime)
        {
            *next++ = { voice.nextTime, voice.channel, noteAt (voice.chord, voice.nextNote++), voice.velocity };
            voice.nextTime += voice.step;
        }
    std::sort (due.begin(), next, [] (const PendingNote& a, const PendingNote& b) { return a.time < b.time; });
    for (auto event = due.begin(); event != next; ++event)
        sound (event->channel, event->note, event->velocity, sampleOffset (event->time));
}

void Processor::begin (int source, int pad, int channel, Chord chord, juce::uint8 velocity, int64_t time)
{
    auto& voice = voices[static_cast<size_t> (source)];
    if (chord == 0)
    {
        end (voice, sampleOffset (time));
        return;
    }

    if (currentLatch && pad >= 0)
    {
        // Latch holds one pad per MIDI channel across mouse, keyboard, and controller input.
        bool toggledOff = false;
        for (auto& other : voices)
            if (other.chord != 0 && other.channel == channel && other.pad >= 0)
            {
                toggledOff |= other.pad == pad;
                end (other, sampleOffset (time));
            }
        if (toggledOff)
            return;
    }
    else
        end (voice, sampleOffset (time));

    const auto step = juce::roundToInt (rate * strumMs.load() / 1000.0);
    voice = { chord, channel, pad, 0, velocity, step, time };
    while (voice.nextNote < noteCount (chord) && voice.nextTime == time)
    {
        sound (channel, noteAt (chord, voice.nextNote++), velocity, sampleOffset (time));
        voice.nextTime += step;
    }
}

void Processor::end (Voice& voice, int sample)
{
    for (int index = 0; index < voice.nextNote; ++index)
        release (voice.channel, noteAt (voice.chord, index), sample);
    voice = {};
}

void Processor::sound (int channel, int note, juce::uint8 velocity, int sample)
{
    auto& count = sounding[static_cast<size_t> (channel - 1)][static_cast<size_t> (note)];
    if (count++ == 0)
        output.addEvent (juce::MidiMessage::noteOn (channel, note, velocity), sample);
}

void Processor::release (int channel, int note, int sample)
{
    auto& count = sounding[static_cast<size_t> (channel - 1)][static_cast<size_t> (note)];
    if (count > 0 && --count == 0)
        output.addEvent (juce::MidiMessage::noteOff (channel, note), sample);
}

void Processor::handleMidi (const juce::MidiMessage& message, int sample, bool bypassed)
{
    const auto channel = message.getChannel();
    if (message.isNoteOnOrOff())
    {
        const auto note = message.getNoteNumber();
        auto& forwarded = direct[static_cast<size_t> (channel - 1)][static_cast<size_t> (note)];
        const auto pad = note - currentTriggerBase;
        if (! bypassed && juce::isPositiveAndBelow (pad, padCount))
        {
            const auto source = (channel - 1) * padCount + pad;
            if (message.isNoteOn())
                begin (source, pad, channel, getPad (pad), message.getVelocity(), blockStart + sample);
            else if (! currentLatch)
                end (voices[static_cast<size_t> (source)], sample);
        }
        else if (message.isNoteOn())
        {
            if (forwarded)
                release (channel, note, sample);
            forwarded = true;
            sound (channel, note, message.getVelocity(), sample);
        }
        else if (forwarded)
        {
            forwarded = false;
            release (channel, note, sample);
        }
        return;
    }

    if (message.isAllNotesOff() || message.isAllSoundOff())
        flush (sample, channel);
    if (message.isSustainPedalOn() || message.isSustainPedalOff())
        sustained[static_cast<size_t> (channel - 1)] = message.isSustainPedalOn();
    output.addEvent (message, sample);
}

void Processor::flush (int sample, int channel)
{
    for (auto& voice : voices)
        if (channel == 0 || voice.channel == channel)
            end (voice, sample);
    for (int ch = 1; ch <= 16; ++ch)
    {
        if (channel != 0 && channel != ch)
            continue;
        const auto channelIndex = static_cast<size_t> (ch - 1);
        for (int note = 0; note < 128; ++note)
        {
            auto& forwarded = direct[channelIndex][static_cast<size_t> (note)];
            if (forwarded)
                release (ch, note, sample);
            forwarded = false;
        }
        if (sustained[channelIndex])
            output.addEvent (juce::MidiMessage::controllerEvent (ch, 64, 0), sample);
        sustained[channelIndex] = false;
    }
}

void Processor::updatePlayingPads()
{
    uint32_t mask = 0;
    for (const auto& voice : voices)
        if (voice.chord != 0 && voice.pad >= 0)
            mask |= 1u << voice.pad;
    playingPads.store (mask);
}

void Processor::playFromEditor (int source, Chord chord, bool down)
{
    const auto writing = fifo.write (1);
    if (writing.blockSize1 + writing.blockSize2 == 0)
        stop();
    else
        writing.forEach ([&] (int index) { commands[static_cast<size_t> (index)] = { source, chord, down }; });
}

Bank Processor::getBank() const
{
    Bank bank {};
    for (int index = 0; index < padCount; ++index)
        bank[static_cast<size_t> (index)] = getPad (index);
    return bank;
}

void Processor::setBank (const Bank& bank)
{
    for (int index = 0; index < padCount; ++index)
        setPad (index, bank[static_cast<size_t> (index)]);
    stop();
}

std::unique_ptr<juce::XmlElement> Processor::makeState() const
{
    auto state = std::make_unique<juce::XmlElement> ("AuroraChords");
    state->setAttribute ("version", 1);
    state->setAttribute ("key", key.load());
    state->setAttribute ("scale", scale.load());
    state->setAttribute ("trigger", triggerBase.load());
    state->setAttribute ("strum", strumMs.load());
    state->setAttribute ("latch", latch.load());
    for (int pad = 0; pad < padCount; ++pad)
    {
        const auto chord = getPad (pad);
        juce::StringArray notes;
        for (int index = 0; index < noteCount (chord); ++index)
            notes.add (juce::String (noteAt (chord, index)));
        state->createNewChildElement ("Pad")->setAttribute ("notes", notes.joinIntoString (","));
    }
    return state;
}

bool Processor::restoreState (const juce::XmlElement* state)
{
    if (state == nullptr || ! state->hasTagName ("AuroraChords") || state->getIntAttribute ("version") != 1)
        return false;

    Bank bank {};
    int index = 0;
    for (const auto* pad : state->getChildWithTagNameIterator ("Pad"))
    {
        if (index >= padCount)
            return false;
        std::vector<int> notes;
        const auto text = pad->getStringAttribute ("notes");
        if (text.isNotEmpty())
            for (const auto& token : juce::StringArray::fromTokens (text, ",", {}))
            {
                if (token.isEmpty() || ! token.containsOnly ("0123456789") || token.length() > 3
                    || token.getIntValue() > 127 || notes.size() == maxNotes)
                    return false;
                notes.push_back (token.getIntValue());
            }
        bank[static_cast<size_t> (index++)] = makeChord (std::move (notes));
    }

    if (index != padCount)
        return false;

    key.store (juce::jlimit (0, 11, state->getIntAttribute ("key", 0)));
    scale.store (juce::jlimit (0, 5, state->getIntAttribute ("scale", 0)));
    triggerBase.store (juce::jlimit (0, 116, state->getIntAttribute ("trigger", 36)));
    strumMs.store (juce::jlimit (0, 45, state->getIntAttribute ("strum", 0)));
    latch.store (state->getBoolAttribute ("latch"));
    setBank (bank);
    return true;
}

void Processor::getStateInformation (juce::MemoryBlock& data)
{
    copyXmlToBinary (*makeState(), data);
}

void Processor::setStateInformation (const void* data, int size)
{
    restoreState (getXmlFromBinary (data, size).get());
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new aurora::Processor(); }
