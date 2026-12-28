#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cstdint>

namespace aurora
{
constexpr int padCount = 12;
constexpr int maxNotes = 8;
constexpr int paletteCount = 14;
using Chord = uint64_t;
using Bank = std::array<Chord, padCount>;

Chord makeChord (std::vector<int> pitches);
int noteCount (Chord chord);
int noteAt (Chord chord, int index);
Chord invert (Chord chord, int steps);
Chord transpose (Chord chord, int semitones);
juce::String chordName (Chord chord);
juce::String noteName (int note, bool includeOctave = true);

Chord paletteChord (int key, int scale, int index);
Bank factoryBank (int preset, int key);
const juce::StringArray& factoryNames();
const juce::StringArray& scaleNames();

struct MidiImport
{
    Bank chords {};
    int count = 0;
    bool truncated = false;
};
MidiImport readMidi (const juce::File& file);
bool writeMidi (const juce::File& file, const Bank& bank);
}
