#pragma once

#include "Processor.h"

namespace aurora
{
class Editor final : public juce::AudioProcessorEditor,
                     public juce::DragAndDropContainer,
                     public juce::FileDragAndDropTarget,
                     private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool isKeyDown) override;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void fileDragMove (const juce::StringArray&, int x, int y) override;
    void fileDragExit (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int x, int y) override;

private:
    class Pad;
    class Theme;
    class ExportButton;
    enum class FileAction { importMidi, exportMidi, loadPreset, savePreset };

    void timerCallback() override;
    void syncControls();
    void playPad (int index, bool down);
    Chord chordFor (int index) const;
    void dropChord (int source, int target, bool copy);
    void showPadMenu (Pad&, int index);
    void chooseFile (FileAction action);
    void dragMidi (juce::Component& source);
    void importMidi (const juce::File&, int target);
    void updateStatus (juce::String);
    int padAt (juce::Point<int>) const;

    Processor& engine;
    std::unique_ptr<Theme> theme;
    std::array<std::unique_ptr<Pad>, padCount + paletteCount> pads;
    juce::ComboBox keyBox, scaleBox, presetBox;
    juce::TextButton loadPreset { "Load preset" }, savePreset { "Save preset" };
    juce::TextButton importButton { "Import MIDI" };
    std::unique_ptr<ExportButton> exportButton;
    juce::TextButton modeButton { "Gate" }, stopButton { "Panic" };
    juce::Slider trigger, strum;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::AlertWindow> noteDialog;
    std::array<bool, padCount> keysDown {};
    juce::String status { "Drag palette chords onto pads. Right-click to edit a voicing." };
    int selectedPad = -1;
    int fileTarget = -2;
};
}
