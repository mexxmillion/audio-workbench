#include "Chords.h"

namespace aurora
{
namespace
{
constexpr int scales[][7] {
    { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 },
    { 0, 2, 3, 5, 7, 8, 11 }, { 0, 2, 3, 5, 7, 9, 10 },
    { 0, 2, 4, 6, 7, 9, 11 }, { 0, 2, 4, 5, 7, 9, 10 }
};

std::vector<int> unpack (Chord chord)
{
    std::vector<int> pitches;
    for (int index = 0; index < noteCount (chord); ++index)
        pitches.push_back (noteAt (chord, index));
    return pitches;
}

unsigned pitchClasses (std::initializer_list<int> pitches)
{
    unsigned mask = 0;
    for (auto pitch : pitches)
        mask |= 1u << pitch;
    return mask;
}

Chord voicing (int root, std::initializer_list<int> intervals)
{
    std::vector<int> notes;
    for (auto interval : intervals)
        notes.push_back (48 + root + interval);
    return makeChord (std::move (notes));
}
}

Chord makeChord (std::vector<int> pitches)
{
    pitches.erase (std::remove_if (pitches.begin(), pitches.end(),
                                  [] (int pitch) { return pitch < 0 || pitch > 127; }),
                   pitches.end());
    std::sort (pitches.begin(), pitches.end());
    pitches.erase (std::unique (pitches.begin(), pitches.end()), pitches.end());
    const auto count = juce::jmin (maxNotes, static_cast<int> (pitches.size()));
    Chord result = static_cast<Chord> (count);
    for (int index = 0; index < count; ++index)
        result |= static_cast<Chord> (pitches[static_cast<size_t> (index)]) << (4 + 7 * index);
    return result;
}

int noteCount (Chord chord) { return juce::jmin (maxNotes, static_cast<int> (chord & 15u)); }
int noteAt (Chord chord, int index) { return static_cast<int> ((chord >> (4 + 7 * index)) & 127u); }

Chord transpose (Chord chord, int semitones)
{
    auto pitches = unpack (chord);
    for (auto& pitch : pitches)
    {
        pitch += semitones;
        if (pitch < 0 || pitch > 127)
            return chord;
    }
    return makeChord (std::move (pitches));
}

Chord invert (Chord chord, int steps)
{
    auto pitches = unpack (chord);
    if (pitches.size() < 2)
        return chord;
    const auto index = steps > 0 ? size_t { 0 } : pitches.size() - 1;
    const auto direction = steps > 0 ? 12 : -12;
    const auto other = steps > 0 ? pitches.back() : pitches.front();
    auto pitch = pitches[index] + direction;
    while (steps > 0 ? pitch <= other : pitch >= other)
        pitch += direction;
    if (pitch < 0 || pitch > 127)
        return chord;
    pitches[index] = pitch;
    return makeChord (std::move (pitches));
}

juce::String noteName (int note, bool includeOctave)
{
    constexpr const char* names[] { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    return juce::String (names[note % 12]) + (includeOctave ? juce::String (note / 12 - 1) : juce::String());
}

juce::String chordName (Chord chord)
{
    const auto count = noteCount (chord);
    if (count == 0)
        return {};
    const auto bass = noteAt (chord, 0);
    const auto bassClass = bass % 12;
    if (count == 1)
        return noteName (bass);

    const std::pair<unsigned, const char*> qualities[] {
        { pitchClasses ({ 0, 4, 7 }), "" }, { pitchClasses ({ 0, 3, 7 }), "m" },
        { pitchClasses ({ 0, 3, 6 }), "dim" }, { pitchClasses ({ 0, 4, 8 }), "aug" },
        { pitchClasses ({ 0, 2, 7 }), "sus2" }, { pitchClasses ({ 0, 5, 7 }), "sus4" },
        { pitchClasses ({ 0, 4, 7, 11 }), "maj7" }, { pitchClasses ({ 0, 3, 7, 10 }), "m7" },
        { pitchClasses ({ 0, 4, 7, 10 }), "7" }, { pitchClasses ({ 0, 3, 6, 10 }), "m7b5" },
        { pitchClasses ({ 0, 3, 6, 9 }), "dim7" }, { pitchClasses ({ 0, 3, 7, 11 }), "m(maj7)" },
        { pitchClasses ({ 0, 4, 8, 11 }), "maj7#5" }, { pitchClasses ({ 0, 2, 4, 7 }), "add9" },
        { pitchClasses ({ 0, 2, 3, 7 }), "m(add9)" }, { pitchClasses ({ 0, 2, 4, 7, 11 }), "maj9" },
        { pitchClasses ({ 0, 2, 3, 7, 10 }), "m9" }, { pitchClasses ({ 0, 4, 7, 9 }), "6" },
        { pitchClasses ({ 0, 3, 7, 9 }), "m6" }, { pitchClasses ({ 0, 2, 4, 7, 10 }), "9" },
        { pitchClasses ({ 0, 7 }), "5" }
    };

    // Test plausible bass and root spellings first for ambiguous chords.
    for (int offset = 0; offset < 12; ++offset)
    {
        const auto root = (bassClass + offset) % 12;
        unsigned mask = 0;
        for (int index = 0; index < count; ++index)
            mask |= 1u << ((noteAt (chord, index) + 12 - root) % 12);
        for (const auto& quality : qualities)
            if (quality.first == mask)
                return noteName (root, false) + quality.second
                     + (offset == 0 ? juce::String() : "/" + noteName (bass, false));
    }
    return noteName (bass, false) + " voicing";
}

Chord paletteChord (int key, int scale, int index)
{
    const auto& mode = scales[juce::jlimit (0, 5, scale)];
    const auto degree = index % 7;
    const auto size = index < 7 ? 3 : 4;
    std::vector<int> notes;
    for (int voice = 0; voice < size; ++voice)
    {
        const auto position = degree + 2 * voice;
        notes.push_back (48 + key + mode[position % 7] + (position / 7) * 12);
    }
    return makeChord (std::move (notes));
}

const juce::StringArray& scaleNames()
{
    static const juce::StringArray names { "Major", "Natural Minor", "Harmonic Minor", "Dorian", "Lydian", "Mixolydian" };
    return names;
}

const juce::StringArray& factoryNames()
{
    static const juce::StringArray names { "Open Sky", "Afterhours", "Velvet Keys", "Tension & Release", "Empty Bank" };
    return names;
}

Bank factoryBank (int preset, int key)
{
    Bank bank {};
    const auto setDegrees = [&] (int scale, std::initializer_list<int> degrees)
    {
        size_t index = 0;
        for (auto degree : degrees)
            bank[index++] = paletteChord (key, scale, degree);
    };
    switch (preset)
    {
        case 0: setDegrees (0, { 0, 4, 5, 3, 1, 7, 12, 10 }); break;
        case 1: setDegrees (1, { 7, 12, 9, 13, 10, 11, 5, 6 }); break;
        case 2:
            bank = { voicing (key, { 0, 7, 11, 14, 16 }), voicing (key + 9, { 0, 7, 10, 14, 15 }),
                     voicing (key + 2, { 0, 7, 10, 14, 15 }), voicing (key + 7, { 0, 5, 7, 10 }),
                     voicing (key + 5, { 0, 7, 11, 14, 16 }), voicing (key + 4, { 0, 7, 10, 15 }) };
            break;
        case 3:
            bank = { voicing (key, { 0, 7, 12, 15 }), voicing (key + 8, { 0, 7, 11, 16 }),
                     voicing (key + 5, { 0, 7, 10, 15 }), voicing (key + 7, { 0, 4, 7, 10 }),
                     voicing (key + 1, { 0, 4, 7, 10 }), voicing (key + 11, { 0, 3, 6, 9 }) };
            break;
        default: break;
    }
    return bank;
}

MidiImport readMidi (const juce::File& file)
{
    MidiImport result;
    juce::FileInputStream stream (file);
    juce::MidiFile midi;
    if (! stream.openedOk() || file.getSize() > 10 * 1024 * 1024 || ! midi.readFrom (stream))
        return result;

    // Use the first pitched track. Group close onsets so a lightly strummed chord fits one pad.
    const auto division = midi.getTimeFormat();
    const auto window = division > 0 ? division / 24.0 : 0.0;
    for (int track = 0; track < midi.getNumTracks(); ++track)
    {
        const auto* sequence = midi.getTrack (track);
        std::vector<int> pitches;
        double onset = 0.0;
        const auto flush = [&]
        {
            if (pitches.empty())
                return;
            if (result.count < padCount)
                result.chords[static_cast<size_t> (result.count++)] = makeChord (pitches);
            else
                result.truncated = true;
            pitches.clear();
        };
        for (const auto* event : *sequence)
        {
            const auto& message = event->message;
            if (! message.isNoteOn() || message.getChannel() == 10)
                continue;
            if (message.getTimeStamp() > onset + window)
                flush();
            if (result.truncated)
                break;
            if (pitches.empty())
                onset = message.getTimeStamp();
            if (std::find (pitches.begin(), pitches.end(), message.getNoteNumber()) == pitches.end())
                pitches.push_back (message.getNoteNumber());
            if (pitches.size() > maxNotes)
                pitches.erase (std::max_element (pitches.begin(), pitches.end()));
        }
        flush();
        if (result.count != 0)
            break;
    }
    return result;
}

bool writeMidi (const juce::File& file, const Bank& bank)
{
    juce::MidiMessageSequence sequence;
    constexpr int ticksPerQuarter = 480;
    int position = 0;
    for (auto chord : bank)
    {
        for (int index = 0; index < noteCount (chord); ++index)
        {
            const auto pitch = noteAt (chord, index);
            sequence.addEvent (juce::MidiMessage::noteOn (1, pitch, juce::uint8 { 96 }), position);
            sequence.addEvent (juce::MidiMessage::noteOff (1, pitch), position + ticksPerQuarter - 1);
        }
        position += ticksPerQuarter;
    }
    if (sequence.getNumEvents() == 0)
        return false;
    juce::MidiFile midi;
    midi.setTicksPerQuarterNote (ticksPerQuarter);
    midi.addTrack (sequence);
    juce::MemoryOutputStream output;
    return midi.writeTo (output, 0) && file.replaceWithData (output.getData(), output.getDataSize());
}
}
