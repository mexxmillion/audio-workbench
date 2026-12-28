#include "Processor.h"
#include <cstdlib>
#include <iostream>

using namespace aurora;
using namespace juce;

namespace
{
void check (bool result, const char* message)
{
    if (! result)
    {
        std::cerr << message << '\n';
        std::exit (1);
    }
}

std::vector<int> notesIn (const MidiBuffer& midi, bool on)
{
    std::vector<int> notes;
    for (const auto event : midi)
    {
        auto message = event.getMessage();
        if (on ? message.isNoteOn() : message.isNoteOff())
            notes.push_back (message.getNoteNumber());
    }
    std::sort (notes.begin(), notes.end());
    return notes;
}

void noteOn (MidiBuffer& midi, int note, int offset = 0)
{
    midi.addEvent (MidiMessage::noteOn (1, note, uint8 { 91 }), offset);
}

void noteOff (MidiBuffer& midi, int note, int offset = 0)
{
    midi.addEvent (MidiMessage::noteOff (1, note), offset);
}
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const auto c = makeChord ({ 60, 64, 67 });
    const auto e = makeChord ({ 64, 67, 71 });
    check (chordName (invert (c, 1)) == "C/E", "Inversion lost its root or bass");
    check (transpose (makeChord ({ 124 }), 12) == makeChord ({ 124 }), "Octave shift clipped a note");
    check (chordName (paletteChord (0, 2, 4)) == "G", "Harmonic minor dominant is wrong");

    Processor processor;
    processor.prepareToPlay (48000.0, 256);
    Bank bank { c, e };
    processor.setBank (bank);
    AudioBuffer<float> audio (2, 256);
    MidiBuffer midi;
    processor.processBlock (audio, midi);
    noteOn (midi, 36, 12);
    processor.processBlock (audio, midi);
    check (notesIn (midi, true) == std::vector<int> ({ 60, 64, 67 }), "Trigger did not play a C chord");
    check ((*midi.begin()).samplePosition == 12 && (*midi.begin()).getMessage().getVelocity() == 91,
           "Trigger timing or velocity was changed");

    midi.clear();
    noteOn (midi, 37);
    noteOff (midi, 36, 100);
    processor.processBlock (audio, midi);
    check (notesIn (midi, true) == std::vector<int> ({ 71 }), "Shared chord notes were retriggered");
    check (notesIn (midi, false) == std::vector<int> ({ 60 }), "Shared notes were released prematurely");
    midi.clear();
    noteOff (midi, 37);
    processor.processBlock (audio, midi);
    check (notesIn (midi, false) == std::vector<int> ({ 64, 67, 71 }), "Chord note-offs were lost");

    midi.clear();
    noteOn (midi, 36);
    noteOn (midi, 60);
    noteOff (midi, 36, 50);
    noteOff (midi, 60, 120);
    processor.processBlock (audio, midi);
    check (notesIn (midi, true) == std::vector<int> ({ 60, 64, 67 }), "Pass-through duplicated a chord note");
    for (const auto event : midi)
        if (event.getMessage().isNoteOff() && event.getMessage().getNoteNumber() == 60)
            check (event.samplePosition == 120, "Shared pass-through note released early");

    midi.clear();
    processor.latch.store (true);
    noteOn (midi, 36);
    noteOff (midi, 36, 100);
    processor.processBlock (audio, midi);
    check (notesIn (midi, false).empty(), "Latch released on key-up");
    midi.clear();
    noteOn (midi, 37);
    processor.processBlock (audio, midi);
    check (processor.getPlayingPads() == 2,
           "Latch did not hand off to the next pad");
    midi.clear();
    processor.stop();
    processor.processBlock (audio, midi);
    check (notesIn (midi, false) == std::vector<int> ({ 64, 67, 71 }), "Panic left latched notes behind");

    midi.clear();
    processor.latch.store (false);
    processor.strumMs.store (10);
    noteOn (midi, 36);
    processor.processBlock (audio, midi);
    check (notesIn (midi, true) == std::vector<int> ({ 60 }), "Strum emitted too early");
    midi.clear();
    processor.processBlock (audio, midi);
    check (notesIn (midi, true) == std::vector<int> ({ 64 }) && (*midi.begin()).samplePosition == 224,
           "Strum carried the wrong sample offset to the next block");
    midi.clear();
    noteOff (midi, 36);
    processor.processBlock (audio, midi);
    check (notesIn (midi, false) == std::vector<int> ({ 60, 64 }) && notesIn (midi, true).empty(),
           "Releasing a pad did not cancel the rest of its strum");

    processor.key.store (3);
    processor.triggerBase.store (48);
    MemoryBlock state;
    processor.getStateInformation (state);
    processor.setBank ({});
    processor.setStateInformation (state.getData(), static_cast<int> (state.getSize()));
    check (processor.getPad (0) == c && processor.getPad (1) == e && processor.key.load() == 3
           && processor.triggerBase.load() == 48 && processor.strumMs.load() == 10,
           "Project state did not round-trip");

    const TemporaryFile file (".mid");
    check (writeMidi (file.getFile(), bank), "Writing a MIDI progression failed");
    const auto imported = readMidi (file.getFile());
    check (imported.count == 2 && imported.chords[0] == c && imported.chords[1] == e,
           "MIDI round-trip did not preserve the chord order and voicings");
    Processor previewProcessor;
    previewProcessor.prepareToPlay (48000.0, 256);
    previewProcessor.playFromEditor (0, previewProcessor.getPad (0), true);
    midi.clear();
    previewProcessor.processBlock (audio, midi);
    check (notesIn (midi, true) == std::vector<int> ({ 48, 52, 55 }),
           "The first editor trigger was dropped");
    previewProcessor.playFromEditor (0, 0, false);
    midi.clear();
    previewProcessor.processBlock (audio, midi);
    check (notesIn (midi, false) == std::vector<int> ({ 48, 52, 55 }), "Editor note-offs were lost");
    std::unique_ptr<AudioProcessorEditor> editor (previewProcessor.createEditor());
    check (editor != nullptr && editor->getWidth() >= 900, "Editor did not open");
    if (argc > 2)
    {
        const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
        FileOutputStream preview { File (argv[2]) };
        check (preview.openedOk() && preview.setPosition (0) && preview.truncate().wasOk()
               && PNGImageFormat().writeImageToStream (image, preview), "Could not write editor preview");
    }
    editor.reset();

    if (argc > 1)
    {
        VST3PluginFormat format;
        OwnedArray<PluginDescription> descriptions;
        format.findAllTypesForFile (descriptions, argv[1]);
        check (descriptions.size() == 1 && descriptions[0]->isInstrument, "VST3 bundle was not scanned as an instrument");
        String error;
        auto hosted = format.createInstanceFromDescription (*descriptions[0], 48000.0, 256, error);
        if (! hosted)
            std::cerr << error << '\n';
        check (hosted != nullptr && hosted->acceptsMidi() && hosted->producesMidi(),
               "VST3 instance did not expose input and output MIDI");
        hosted->prepareToPlay (48000.0, 256);
        midi.clear();
        noteOn (midi, 36, 13);
        hosted->processBlock (audio, midi);
        check (notesIn (midi, true) == std::vector<int> ({ 48, 52, 55 }) && (*midi.begin()).samplePosition == 13,
               "VST3 host did not receive the generated chord");
        midi.clear();
        noteOff (midi, 36, 73);
        hosted->processBlock (audio, midi);
        check (notesIn (midi, false) == std::vector<int> ({ 48, 52, 55 }) && (*midi.begin()).samplePosition == 73,
               "VST3 host did not receive the chord note-offs");
        hosted->releaseResources();
    }
}
