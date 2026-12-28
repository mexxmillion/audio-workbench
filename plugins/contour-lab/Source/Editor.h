#pragma once

#include "Processor.h"
#include <juce_gui_basics/juce_gui_basics.h>

class ContourEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ContourEditor(ContourProcessor&);
    ~ContourEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class CurveEditor final : public juce::Component
    {
    public:
        explicit CurveEditor(ContourProcessor& p) : effect(p) {}
        void paint(juce::Graphics&) override;
        void mouseDown(const juce::MouseEvent&) override;
        void mouseDrag(const juce::MouseEvent&) override;
        void mouseUp(const juce::MouseEvent&) override;
        void select(int next);
    private:
        juce::Rectangle<float> plot() const;
        ContourProcessor& effect;
        int lane = 0, dragPoint = -1;
    };

    using ChoiceAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    void timerCallback() override;
    void selectLane(int);
    void addCombo(juce::ComboBox&, const juce::StringArray&, const juce::String& caption);
    void addSlider(juce::Slider&, const juce::String& caption, const juce::String& suffix);
    void label(juce::Label&, const juce::String&);
    void choosePresetFile(bool save);
    void setStatus(const juce::String&);

    ContourProcessor& effect;
    juce::LookAndFeel_V4 theme;
    CurveEditor curve;
    std::array<juce::TextButton, ContourProcessor::laneCount> tabs;
    juce::ComboBox factory, shape, rate, interpolation, mode, inputChannel, outputChannel, source, filterMode;
    juce::Slider depth, mix, inputCC, outputCC, resonance, filterStart, filterEnd;
    juce::TextButton laneEnabled { "Enable lane" };
    juce::TextButton openButton { "Open" }, saveButton { "Save" };
    juce::Label shapeLabel, rateLabel, interpLabel, depthLabel, mixLabel, modeLabel, inLabel, outLabel,
                inputCCLabel, outputCCLabel, sourceLabel, filterModeLabel, resonanceLabel, filterStartLabel, filterEndLabel, status;
    std::vector<std::unique_ptr<ChoiceAttachment>> choices;
    std::vector<std::unique_ptr<SliderAttachment>> sliders;
    std::unique_ptr<ChoiceAttachment> rateAttachment, interpAttachment;
    std::unique_ptr<SliderAttachment> depthAttachment;
    std::unique_ptr<ButtonAttachment> enabledAttachment;
    std::unique_ptr<juce::FileChooser> fileChooser;
    int activeLane = 0;
};
