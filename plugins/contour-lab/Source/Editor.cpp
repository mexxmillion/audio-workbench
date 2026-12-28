#include "Editor.h"

namespace
{
const juce::Colour canvas { 0xff10151e };
const juce::Colour panel { 0xff171f2c };
const juce::Colour border { 0xff303b4d };
const juce::Colour ink { 0xffedf1f8 };
const juce::Colour muted { 0xffa6b1c3 };
const std::array<juce::Colour, ContourProcessor::laneCount> accents {
    juce::Colour(0xffffb276), juce::Colour(0xff8ee3c1), juce::Colour(0xff91bcff),
    juce::Colour(0xffee9fbd), juce::Colour(0xffd6c2ff), juce::Colour(0xfff5d18a)
};

juce::Font font(float size, bool bold = false)
{
    return juce::Font(juce::FontOptions(size, bold ? juce::Font::bold : juce::Font::plain));
}
}

ContourEditor::ContourEditor(ContourProcessor& p)
    : AudioProcessorEditor(p), effect(p), curve(p)
{
    theme.setColour(juce::ComboBox::backgroundColourId, panel);
    theme.setColour(juce::ComboBox::outlineColourId, border);
    theme.setColour(juce::ComboBox::textColourId, ink);
    theme.setColour(juce::ComboBox::arrowColourId, muted);
    theme.setColour(juce::PopupMenu::backgroundColourId, panel);
    theme.setColour(juce::PopupMenu::textColourId, ink);
    theme.setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff385473));
    theme.setColour(juce::TextButton::buttonColourId, panel);
    theme.setColour(juce::TextButton::textColourOffId, ink);
    theme.setColour(juce::TextButton::textColourOnId, canvas);
    theme.setColour(juce::Slider::backgroundColourId, border);
    theme.setColour(juce::Slider::trackColourId, accents[0]);
    theme.setColour(juce::Slider::thumbColourId, ink);
    theme.setColour(juce::Slider::textBoxTextColourId, ink);
    theme.setColour(juce::Slider::textBoxBackgroundColourId, panel);
    theme.setColour(juce::Slider::textBoxOutlineColourId, border);
    setLookAndFeel(&theme);
    addAndMakeVisible(curve);

    for (size_t lane = 0; lane < tabs.size(); ++lane)
    {
        auto& tab = tabs[lane];
        tab.setButtonText(ContourProcessor::laneNames[lane]);
        tab.setColour(juce::TextButton::buttonOnColourId, accents[lane]);
        tab.onClick = [this, lane] { selectLane(int(lane)); };
        addAndMakeVisible(tab);
    }

    addCombo(factory, {}, "Factory Presets");
    const auto names = ContourProcessor::factoryNames();
    for (int i = 0; i < names.size(); ++i)
    {
        if (i == 0 || i == 12 || i == 17)
            factory.addSectionHeading(i == 0 ? "ESSENTIALS" : i == 12 ? "TRANCE" : "LO-FI");
        factory.addItem(names[i], i + 1);
    }
    factory.setTextWhenNothingSelected("Factory presets");
    factory.onChange = [this]
    {
        const int index = factory.getSelectedItemIndex();
        if (index >= 0)
        {
            const auto name = factory.getText();
            effect.loadFactory(index);
            if (index >= 12)
            {
                const int lane = (index == 15 || index == 16 || index == 19) ? ContourProcessor::repeatLane
                                                                            : index == 12 || index == 20 ? 0 : 1;
                selectLane(lane);
            }
            factory.setSelectedId(0, juce::dontSendNotification);
            setStatus("Loaded " + name);
            curve.repaint();
        }
    };

    openButton.setTitle("Open user preset");
    saveButton.setTitle("Save user preset");
    addAndMakeVisible(openButton);
    addAndMakeVisible(saveButton);
    openButton.onClick = [this] { choosePresetFile(false); };
    saveButton.onClick = [this] { choosePresetFile(true); };

    juce::StringArray shapes;
    for (auto* name : ContourProcessor::shapeNames)
        shapes.add(name);
    addCombo(shape, shapes, "Shape template");
    shape.setTextWhenNothingSelected("Choose shape");
    shape.onChange = [this]
    {
        if (const int index = shape.getSelectedItemIndex(); index >= 0)
        {
            effect.setCurve(activeLane, ContourProcessor::makeShape(index));
            const int style = index == 1 ? 1 : index == 5 || index >= 7 ? 2 : 0;
            interpolation.setSelectedItemIndex(style, juce::sendNotificationSync);
            effect.updateHostDisplay(juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged(true));
            shape.setSelectedId(0, juce::dontSendNotification);
            curve.repaint();
        }
    };
    label(shapeLabel, "SHAPE");

    auto attachChoice = [this](juce::ComboBox& box, juce::Label& title, const char* id, const char* caption)
    {
        auto* parameter = static_cast<juce::AudioParameterChoice*>(effect.parameters.getParameter(id));
        addCombo(box, parameter->choices, caption);
        label(title, caption);
        choices.push_back(std::make_unique<ChoiceAttachment>(effect.parameters, id, box));
    };
    attachChoice(mode, modeLabel, "mode", "TRIGGER");
    attachChoice(inputChannel, inLabel, "inChannel", "IN CH");
    attachChoice(outputChannel, outLabel, "outChannel", "OUT CH");
    attachChoice(source, sourceLabel, "sidechain", "AUDIO SOURCE");
    attachChoice(filterMode, filterModeLabel, "filterMode", "FILTER TYPE");

    auto attachSlider = [this](juce::Slider& slider, juce::Label& title, const char* id,
                               const char* caption, const char* suffix)
    {
        addSlider(slider, caption, suffix);
        label(title, caption);
        sliders.push_back(std::make_unique<SliderAttachment>(effect.parameters, id, slider));
    };
    attachSlider(mix, mixLabel, "mix", "MIX", " %");
    attachSlider(inputCC, inputCCLabel, "inCC", "IN CC", "");
    attachSlider(outputCC, outputCCLabel, "outCC", "OUT CC", "");
    attachSlider(resonance, resonanceLabel, "resonance", "RESONANCE", " %");
    attachSlider(filterStart, filterStartLabel, "filterStart", "FREQ AT 0% (HZ)", "");
    attachSlider(filterEnd, filterEndLabel, "filterEnd", "FREQ AT 100% (HZ)", "");
    laneEnabled.setClickingTogglesState(true);
    laneEnabled.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff8ee3c1));
    addAndMakeVisible(laneEnabled);
    addCombo(rate, {}, "Length");
    addCombo(interpolation, { "Linear", "Smooth", "Step" }, "Interpolation");
    label(rateLabel, "LENGTH");
    label(interpLabel, "INTERPOLATION");
    addSlider(depth, "Lane Depth", " %");
    label(depthLabel, "DEPTH");

    label(status, {});
    status.setJustificationType(juce::Justification::centredLeft);
    selectLane(0);
    setResizable(true, false);
    setResizeLimits(820, 550, 1400, 950);
    setSize(980, 650);
    startTimerHz(30);
}

ContourEditor::~ContourEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void ContourEditor::addCombo(juce::ComboBox& box, const juce::StringArray& items, const juce::String& caption)
{
    box.addItemList(items, 1);
    box.setTitle(caption);
    addAndMakeVisible(box);
}

void ContourEditor::addSlider(juce::Slider& slider, const juce::String& caption, const juce::String& suffix)
{
    slider.setSliderStyle(juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 54, 30);
    slider.setTextValueSuffix(suffix);
    slider.setTitle(caption);
    addAndMakeVisible(slider);
}

void ContourEditor::label(juce::Label& target, const juce::String& title)
{
    target.setText(title, juce::dontSendNotification);
    target.setColour(juce::Label::textColourId, muted);
    target.setFont(font(12.0f, true));
    addAndMakeVisible(target);
}

void ContourEditor::selectLane(int lane)
{
    activeLane = lane;
    for (size_t i = 0; i < tabs.size(); ++i)
        tabs[i].setToggleState(int(i) == lane, juce::dontSendNotification);
    depthAttachment.reset();
    enabledAttachment.reset();
    rateAttachment.reset();
    rate.clear(juce::dontSendNotification);
    const auto rateID = effect.laneParameter(lane, "rate");
    auto* rateParam = static_cast<juce::AudioParameterChoice*>(effect.parameters.getParameter(rateID));
    rate.addItemList(rateParam->choices, 1);
    interpAttachment.reset();
    depth.setColour(juce::Slider::trackColourId, accents[size_t(lane)]);
    depthAttachment = std::make_unique<SliderAttachment>(effect.parameters, effect.laneParameter(lane, "depth"), depth);
    rateAttachment = std::make_unique<ChoiceAttachment>(effect.parameters, rateID, rate);
    interpAttachment = std::make_unique<ChoiceAttachment>(effect.parameters, effect.laneParameter(lane, "interp"), interpolation);
    enabledAttachment = std::make_unique<ButtonAttachment>(effect.parameters, effect.laneParameter(lane, "enabled"), laneEnabled);
    curve.select(lane);
    for (auto* filterControl : std::array<juce::Component*, 8> { &filterMode, &filterModeLabel, &resonance, &resonanceLabel,
                                                                  &filterStart, &filterStartLabel, &filterEnd, &filterEndLabel })
        filterControl->setVisible(lane == 1);
    setStatus("All active lanes run together. Click to add a point, drag to move it, or right-click to remove it.");
    timerCallback();
    resized();
}

void ContourEditor::paint(juce::Graphics& g)
{
    g.fillAll(canvas);
    g.setColour(ink);
    g.setFont(font(36.0f, true));
    g.drawText("Contour Lab", 26, 16, 360, 50, juce::Justification::centredLeft);
    g.setColour(border);
    g.drawHorizontalLine(76, 26.0f, float(getWidth() - 26));
    g.drawHorizontalLine(getHeight() - 114, 26.0f, float(getWidth() - 26));
}

void ContourEditor::resized()
{
    auto area = getLocalBounds().reduced(26, 18);
    auto top = area.removeFromTop(47);
    saveButton.setBounds(top.removeFromRight(60).withSizeKeepingCentre(60, 31));
    top.removeFromRight(8);
    openButton.setBounds(top.removeFromRight(60).withSizeKeepingCentre(60, 31));
    top.removeFromRight(10);
    factory.setBounds(top.removeFromRight(198).withSizeKeepingCentre(198, 31));
    area.removeFromTop(25);

    auto tabRow = area.removeFromTop(36);
    for (size_t lane = 0; lane < tabs.size(); ++lane)
    {
        const auto remaining = int(tabs.size() - lane);
        tabs[lane].setBounds(tabRow.removeFromLeft((tabRow.getWidth() - 8 * (remaining - 1)) / remaining));
        if (lane + 1 < tabs.size())
            tabRow.removeFromLeft(8);
    }
    area.removeFromTop(12);
    status.setBounds(area.removeFromBottom(23));
    auto midiRow = area.removeFromBottom(58);
    area.removeFromBottom(24);
    auto laneRow = area.removeFromBottom(55);
    area.removeFromBottom(14);
    juce::Rectangle<int> filterRow;
    if (activeLane == 1)
    {
        filterRow = area.removeFromBottom(53);
        area.removeFromBottom(8);
    }
    curve.setBounds(area);

    auto field = [](juce::Rectangle<int>& row, int width, juce::Label& name, juce::Component& control)
    {
        auto cell = row.removeFromLeft(width);
        name.setBounds(cell.removeFromTop(21));
        control.setBounds(cell.removeFromTop(32));
        row.removeFromLeft(10);
    };

    laneEnabled.setBounds(laneRow.removeFromRight(94).withTrimmedTop(21).removeFromTop(32));
    laneRow.removeFromRight(10);
    field(laneRow, 130, shapeLabel, shape);
    field(laneRow, 120, rateLabel, rate);
    field(laneRow, 137, interpLabel, interpolation);
    field(laneRow, laneRow.getWidth() / 2 - 5, depthLabel, depth);
    field(laneRow, laneRow.getWidth(), mixLabel, mix);

    if (activeLane == 1)
    {
        field(filterRow, 158, filterModeLabel, filterMode);
        field(filterRow, 158, resonanceLabel, resonance);
        field(filterRow, 160, filterStartLabel, filterStart);
        field(filterRow, 160, filterEndLabel, filterEnd);
    }

    field(midiRow, 144, modeLabel, mode);
    field(midiRow, 72, inLabel, inputChannel);
    field(midiRow, 115, inputCCLabel, inputCC);
    field(midiRow, 75, outLabel, outputChannel);
    field(midiRow, 115, outputCCLabel, outputCC);
    field(midiRow, 135, sourceLabel, source);
}

void ContourEditor::timerCallback()
{
    for (size_t lane = 0; lane < tabs.size(); ++lane)
        tabs[lane].setButtonText(juce::String(ContourProcessor::laneNames[lane]) + (effect.isLaneActive(int(lane)) ? "  ·  Active" : "  ·  Off"));
    laneEnabled.setButtonText(laneEnabled.getToggleState() ? "Lane enabled" : "Lane bypassed");
    const bool ccMode = int(effect.value("mode")) == 3;
    inputCC.setEnabled(ccMode);
    inputCCLabel.setAlpha(ccMode ? 1.0f : 0.55f);
    curve.repaint();
}

void ContourEditor::setStatus(const juce::String& message)
{
    status.setText(message, juce::dontSendNotification);
}

void ContourEditor::choosePresetFile(bool save)
{
    if (fileChooser)
        return;
    const auto folder = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    fileChooser = std::make_unique<juce::FileChooser>(save ? "Save Contour Lab Preset" : "Open Contour Lab Preset",
                                                      save ? folder.getChildFile("Contour Preset.contour") : folder,
                                                      "*.contour");
    const int flags = juce::FileBrowserComponent::canSelectFiles
        | (save ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                : juce::FileBrowserComponent::openMode);
    fileChooser->launchAsync(flags, [safe = juce::Component::SafePointer<ContourEditor>(this), save](const juce::FileChooser& chooser)
    {
        if (safe == nullptr)
            return;
        const auto path = chooser.getResult();
        if (path != juce::File())
        {
            juce::MemoryBlock data;
            if (save)
            {
                const auto destination = path.withFileExtension(".contour");
                safe->effect.getStateInformation(data);
                const bool written = destination.replaceWithData(data.getData(), data.getSize());
                safe->setStatus(written ? "Saved " + destination.getFileName() : "Could not save preset.");
            }
            else
            {
                const bool loaded = path.getSize() <= 1024 * 1024 && path.loadFileAsData(data)
                    && safe->effect.readPreset(data.getData(), int(data.getSize()));
                if (loaded)
                    safe->effect.updateHostDisplay(juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged(true));
                safe->setStatus(loaded ? "Loaded " + path.getFileName() : "Could not open this preset.");
            }
        }
        juce::MessageManager::callAsync([safe]
        {
            if (safe != nullptr)
                safe->fileChooser.reset();
        });
    });
}

juce::Rectangle<float> ContourEditor::CurveEditor::plot() const
{
    return getLocalBounds().toFloat().withTrimmedLeft(45.0f).withTrimmedRight(23.0f)
                                     .withTrimmedTop(22.0f).withTrimmedBottom(30.0f);
}

void ContourEditor::CurveEditor::select(int next)
{
    lane = next;
    dragPoint = -1;
    setTitle(juce::String(ContourProcessor::laneNames[size_t(lane)]) + " curve");
    repaint();
}

void ContourEditor::CurveEditor::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(panel);
    g.fillRoundedRectangle(bounds, 10.0f);
    g.setColour(border);
    g.drawRoundedRectangle(bounds, 10.0f, 1.0f);

    const auto graph = plot();
    const auto accent = accents[size_t(lane)];
    const auto points = effect.getCurve(lane);
    const auto interp = int(effect.value(effect.laneParameter(lane, "interp")));
    const auto xAt = [&graph](float phase) { return graph.getX() + graph.getWidth() * phase; };
    const auto yAt = [&graph](float value) { return graph.getBottom() - graph.getHeight() * value; };

    g.setFont(font(11.0f));
    for (int i = 0; i <= 16; ++i)
    {
        const auto x = xAt(float(i) / 16.0f);
        g.setColour(border.withAlpha(i % 4 == 0 ? 1.0f : 0.5f));
        g.drawLine(x, graph.getY(), x, graph.getBottom());
        if (i % 4 == 0)
        {
            g.setColour(muted);
            g.drawText(juce::String(i * 100 / 16) + "%", juce::Rectangle<float>(x - 21.0f, graph.getBottom() + 7.0f, 42.0f, 15.0f),
                       juce::Justification::centred);
        }
    }
    for (int i = 0; i <= 4; ++i)
    {
        const auto y = yAt(float(i) / 4.0f);
        g.setColour(border);
        g.drawLine(graph.getX(), y, graph.getRight(), y);
        if (i % 2 == 0)
        {
            g.setColour(muted);
            g.drawText(juce::String(i * 25), juce::Rectangle<float>(4.0f, y - 7.0f, 31.0f, 14.0f),
                       juce::Justification::centredRight);
        }
    }

    juce::Path line;
    line.startNewSubPath(xAt(0.0f), yAt(points.values.front()));
    int previous = 0;
    for (int point = 1; point < ContourProcessor::pointCount; ++point)
    {
        if ((points.points & (1u << point)) == 0)
            continue;
        const auto phase = float(point) / 16.0f;
        if (interp == 2)
            line.lineTo(xAt(phase), yAt(points.values[size_t(previous)]));
        else if (interp == 1)
        {
            constexpr int subdivisions = 16;
            for (int segment = 1; segment < subdivisions; ++segment)
            {
                const auto subPhase = (float(previous) + float(point - previous) * float(segment) / float(subdivisions)) / 16.0f;
                line.lineTo(xAt(subPhase), yAt(ContourProcessor::sampleCurve(points, subPhase, interp)));
            }
        }
        line.lineTo(xAt(phase), yAt(points.values[size_t(point)]));
        previous = point;
    }
    auto fill = line;
    fill.lineTo(graph.getRight(), graph.getBottom());
    fill.lineTo(graph.getX(), graph.getBottom());
    fill.closeSubPath();
    g.setGradientFill(juce::ColourGradient(accent.withAlpha(0.27f), 0.0f, graph.getY(),
                                          accent.withAlpha(0.035f), 0.0f, graph.getBottom(), false));
    g.fillPath(fill);
    g.setColour(accent);
    g.strokePath(line, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    for (size_t point = 0; point < points.values.size(); ++point)
    {
        const auto x = xAt(float(point) / 16.0f);
        if ((points.points & (1u << point)) == 0)
            continue;
        const auto y = yAt(points.values[point]);
        g.setColour(panel);
        g.fillEllipse(x - 4.0f, y - 4.0f, 8.0f, 8.0f);
        g.setColour(accent);
        g.drawEllipse(x - 4.0f, y - 4.0f, 8.0f, 8.0f, 1.5f);
    }
    const auto phase = effect.getPhase(lane);
    const auto playX = xAt(phase);
    const auto playY = yAt(effect.sampleCurve(points, phase, interp));
    g.setColour(ink.withAlpha(0.55f));
    g.drawVerticalLine(juce::roundToInt(playX), graph.getY(), graph.getBottom());
    g.setColour(ink);
    g.fillEllipse(playX - 3.5f, playY - 3.5f, 7.0f, 7.0f);
}

void ContourEditor::CurveEditor::mouseDown(const juce::MouseEvent& event)
{
    dragPoint = -1;
    const auto graph = plot();
    if (!graph.expanded(8.0f).contains(event.position))
        return;

    constexpr int last = ContourProcessor::pointCount - 1;
    auto curveData = effect.getCurve(lane);
    const int slot = juce::jlimit(0, last, juce::roundToInt(float(last) * (event.position.x - graph.getX()) / graph.getWidth()));
    const float y = graph.getBottom() - graph.getHeight() * curveData.values[size_t(slot)];
    const bool hit = (curveData.points & (1u << slot)) != 0 && std::abs(event.position.y - y) <= 12.0f;
    if (event.mods.isPopupMenu())
    {
        if (hit && slot > 0 && slot < last)
        {
            curveData.points &= ~(1u << slot);
            effect.setCurve(lane, curveData);
            effect.updateHostDisplay(juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged(true));
            repaint();
        }
        return;
    }
    if (event.mods.isLeftButtonDown())
    {
        dragPoint = slot;
        if (!hit)
            mouseDrag(event);
    }
}

void ContourEditor::CurveEditor::mouseDrag(const juce::MouseEvent& event)
{
    if (!event.mods.isLeftButtonDown() || dragPoint < 0)
        return;
    const auto graph = plot();
    constexpr int last = ContourProcessor::pointCount - 1;
    auto curveData = effect.getCurve(lane);
    int low = dragPoint, high = dragPoint;
    if (dragPoint > 0 && dragPoint < last)
    {
        while ((curveData.points & (1u << (low - 1))) == 0)
            --low;
        while ((curveData.points & (1u << (high + 1))) == 0)
            ++high;
    }
    const int slot = juce::jlimit(low, high, juce::roundToInt(float(last) * (event.position.x - graph.getX()) / graph.getWidth()));
    curveData.points &= ~(1u << dragPoint);
    curveData.points |= 1u << slot;
    curveData.values[size_t(slot)] = juce::jlimit(0.0f, 1.0f, (graph.getBottom() - event.position.y) / graph.getHeight());
    effect.setCurve(lane, curveData);
    dragPoint = slot;
    repaint();
}

void ContourEditor::CurveEditor::mouseUp(const juce::MouseEvent&)
{
    if (dragPoint >= 0)
        effect.updateHostDisplay(juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged(true));
    dragPoint = -1;
}
