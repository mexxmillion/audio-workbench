#include "Processor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <cstdlib>
#include <iostream>

namespace
{
void require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

void set(ContourProcessor& instance, const juce::String& id, float value)
{
    auto* parameter = instance.parameters.getParameter(id);
    parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
}

void fill(juce::AudioBuffer<float>& audio, float value)
{
    for (int channel = 0; channel < audio.getNumChannels(); ++channel)
        for (int sample = 0; sample < audio.getNumSamples(); ++sample)
            audio.setSample(channel, sample, value);
}

struct Playhead : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo position;
        position.setPpqPosition(beat);
        position.setBpm(120.0);
        position.setIsPlaying(true);
        return position;
    }
    double beat = 4.5;
};
}

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI initialise;
    ContourProcessor effect;
    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer midi;
    Playhead playhead;
    effect.setPlayHead(&playhead);

    effect.loadFactory(0);
    effect.prepareToPlay(48000.0, 512);
    fill(audio, 0.5f);
    effect.processBlock(audio, midi);
    require(std::abs(audio.getSample(0, 511) - 0.5f) < 0.001f, "Init should pass dry audio");
    require(std::abs(effect.getPhase(0) - float(0.5 + 511.0 / 24000.0)) < 0.0001f, "Curve should follow host PPQ");

    effect.setCurve(0, {});
    set(effect, "lane0_depth", 100.0f);
    set(effect, "mode", 2.0f);
    set(effect, "inChannel", 3.0f);
    fill(audio, 0.5f);
    midi.addEvent(juce::MidiMessage::noteOn(2, 60, uint8_t(100)), 30);
    effect.processBlock(audio, midi);
    require(audio.getSample(0, 511) > 0.49f, "Wrong MIDI channel should leave the gate inactive");

    fill(audio, 0.5f);
    midi.addEvent(juce::MidiMessage::noteOn(3, 60, uint8_t(100)), 64);
    effect.processBlock(audio, midi);
    require(audio.getSample(0, 63) > 0.49f && audio.getSample(0, 511) < 0.01f,
            "Matching note should gate audio from its sample offset");

    fill(audio, 0.5f);
    midi.addEvent(juce::MidiMessage::noteOff(3, 60), 70);
    effect.processBlock(audio, midi);
    require(audio.getSample(0, 69) < 0.01f && audio.getSample(0, 511) > 0.49f,
            "Matching note-off should release the gate");

    set(effect, "mode", 3.0f);
    set(effect, "inCC", 21.0f);
    fill(audio, 0.5f);
    midi.addEvent(juce::MidiMessage::controllerEvent(3, 21, 0), 0);
    effect.processBlock(audio, midi);
    require(audio.getSample(0, 511) > 0.49f, "CC value 0 should disable the modulation depth");
    fill(audio, 0.5f);
    midi.addEvent(juce::MidiMessage::controllerEvent(3, 21, 127), 0);
    effect.processBlock(audio, midi);
    require(audio.getSample(0, 511) < 0.01f, "CC value 127 should restore the modulation depth");

    effect.loadFactory(11);
    set(effect, "outChannel", 11.0f);
    set(effect, "outCC", 22.0f);
    effect.processBlock(audio, midi);
    require(!midi.isEmpty(), "The MIDI CC curve should generate output");
    for (const auto event : midi)
    {
        const auto message = event.getMessage();
        require(message.isController() && message.getChannel() == 12 && message.getControllerNumber() == 22,
                "Output should use the selected channel and controller");
    }

    const auto ramp = ContourProcessor::makeShape(2);
    require(ramp.points == ContourProcessor::endpoints
                && std::abs(ContourProcessor::sampleCurve(ramp, 0.25, 0) - 0.25f) < 0.0001f,
            "A ramp should need only two editable points");
    const auto pulse = ContourProcessor::makeShape(5);
    require(ContourProcessor::sampleCurve(pulse, 0.49, 2) > 0.99f
                && ContourProcessor::sampleCurve(pulse, 0.5, 2) < 0.01f,
            "Sparse step edges should stay on the grid");

    auto curve = effect.getCurve(4);
    curve.values[5] = 0.318f;
    curve.points |= 1u << 5;
    effect.setCurve(4, curve);
    juce::MemoryBlock saved;
    effect.getStateInformation(saved);
    ContourProcessor restored;
    require(restored.readPreset(saved.getData(), int(saved.getSize())), "Preset state should reload");
    require(std::abs(restored.getCurve(4).values[5] - 0.318f) < 0.0001f
            && restored.getCurve(4).points == curve.points
            && int(restored.value("outChannel")) == 11 && int(restored.value("outCC")) == 22,
            "Preset should restore curves and routing");

    effect.loadFactory(0);
    require(effect.getBus(true, 1)->enable(true), "The sidechain input should be enableable");
    effect.prepareToPlay(48000.0, 512);
    set(effect, "sidechain", 1.0f);
    juce::AudioBuffer<float> sidechainAudio(4, 512);
    fill(sidechainAudio, 0.25f);
    sidechainAudio.applyGain(2, 0, 512, 2.0f);
    sidechainAudio.applyGain(3, 0, 512, 3.0f);
    effect.processBlock(sidechainAudio, midi);
    require(std::abs(sidechainAudio.getSample(0, 511) - 0.5f) < 0.001f
            && std::abs(sidechainAudio.getSample(1, 511) - 0.75f) < 0.001f,
            "Sidechain source should route stereo audio to the output");

    ContourProcessor repeat;
    repeat.loadFactory(0);
    set(repeat, "lane5_depth", 100.0f);
    set(repeat, "lane5_rate", 0.0f);
    auto repeatShape = ContourProcessor::makeShape(0);
    repeatShape.values.fill(1.0f);
    repeat.setCurve(5, repeatShape);
    repeat.prepareToPlay(48000.0, 2000);
    juce::AudioBuffer<float> repeatAudio(2, 2000);
    fill(repeatAudio, 0.6f);
    for (int channel = 0; channel < 2; ++channel)
        for (int i = 1500; i < 2000; ++i)
            repeatAudio.setSample(channel, i, -0.25f);
    repeat.processBlock(repeatAudio, midi);
    require(std::abs(repeatAudio.getSample(0, 1200) - 0.6f) < 0.001f
                && repeatAudio.getSample(0, 1999) > 0.55f,
            "Beat repeat should replay captured audio across the slice boundary");
    fill(repeatAudio, -0.25f);
    repeat.processBlock(repeatAudio, midi);
    require(repeatAudio.getSample(1, 900) > 0.55f, "Repeat audio should survive a block boundary");
    set(repeat, "lane5_enabled", 0.0f);
    fill(repeatAudio, -0.25f);
    repeat.processBlock(repeatAudio, midi);
    require(!repeat.isLaneActive(5) && repeatAudio.getSample(0, 900) < -0.24f,
            "Bypassing the Repeat lane should mute it and retain its depth");

    set(repeat, "lane1_depth", 100.0f);
    set(repeat, "filterMode", 4.0f);
    set(repeat, "filterStart", 900.0f);
    set(repeat, "filterEnd", 900.0f);
    fill(repeatAudio, 0.5f);
    repeat.processBlock(repeatAudio, midi);
    require(std::abs(repeatAudio.getSample(0, 1999)) < 0.001f, "18 dB high-pass should reject DC");
    set(repeat, "lane1_enabled", 0.0f);
    fill(repeatAudio, 0.5f);
    repeat.processBlock(repeatAudio, midi);
    require(repeatAudio.getSample(0, 1999) > 0.49f, "Filter bypass should restore dry audio");

    auto legacy = juce::ValueTree::fromXml(*ContourProcessor::getXmlFromBinary(saved.getData(), int(saved.getSize())));
    legacy.setProperty("version", 1, nullptr);
    auto legacyCurves = legacy.getChildWithName("Curves");
    legacyCurves.removeChild(5, nullptr);
    for (auto child : legacyCurves)
        child.removeProperty("points", nullptr);
    for (int i = legacy.getNumChildren() - 1; i >= 0; --i)
    {
        const auto id = legacy.getChild(i).getProperty("id").toString();
        if (id.startsWith("lane5_") || id.endsWith("_enabled") || id.startsWith("filter") || id == "resonance")
            legacy.removeChild(i, nullptr);
    }
    ContourProcessor::copyXmlToBinary(*legacy.createXml(), saved);
    require(repeat.readPreset(saved.getData(), int(saved.getSize())), "v0.1 presets should still open");
    require(repeat.getCurve(4).points == ContourProcessor::allPoints && int(repeat.value("filterMode")) == 0
                && std::abs(repeat.value("lane5_depth")) < 0.001f && repeat.value("lane1_enabled") > 0.5f,
            "Older preset state should preserve its points and default new controls");

    if (argc == 2)
    {
        ContourProcessor previewEffect;
        previewEffect.loadFactory(13);
        std::unique_ptr<juce::AudioProcessorEditor> editor(previewEffect.createEditorIfNeeded());
        for (auto* child : editor->getChildren())
            if (auto* tab = dynamic_cast<juce::TextButton*>(child); tab != nullptr && tab->getButtonText().startsWith("Filter"))
                tab->onClick();
        const auto preview = editor->createComponentSnapshot(editor->getLocalBounds(), true, 1.0f);
        const auto path = juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]);
        juce::FileOutputStream output(path);
        require(output.openedOk() && output.setPosition(0) && output.truncate().wasOk()
                && juce::PNGImageFormat().writeImageToStream(preview, output),
                "Could not write editor preview");
    }
    std::cout << "Transport, filters, repeat, sparse curves, MIDI, sidechain and preset compatibility checks passed\n";
}
