#include "Editor.h"

namespace aurora
{
namespace
{
using namespace juce;
const Colour background { 0xff101820 }, panel { 0xff18242f }, panelBright { 0xff233746 };
const Colour foreground { 0xfff2f5ed }, muted { 0xffa2b5bd }, edge { 0xff354b59 };
const Colour teal { 0xff96e7cc }, amber { 0xffffcc88 };
constexpr char keys[] = "1234567890-=";
constexpr const char* degrees[] { "I", "II", "III", "IV", "V", "VI", "VII" };

Font font (float height, bool bold = false)
{
    return Font (FontOptions (height, bold ? Font::bold : Font::plain));
}

void drawText (Graphics& g, const String& value, Rectangle<int> bounds, float size,
               Colour colour, Justification justification = Justification::centredLeft, bool bold = false)
{
    g.setFont (font (size, bold));
    g.setColour (colour);
    g.drawFittedText (value, bounds, justification, 1, 0.65f);
}
}

class Editor::Theme final : public LookAndFeel_V4
{
public:
    Theme()
    {
        setColour (ComboBox::backgroundColourId, panel);
        setColour (ComboBox::outlineColourId, edge);
        setColour (ComboBox::textColourId, foreground);
        setColour (ComboBox::arrowColourId, teal);
        setColour (TextButton::buttonColourId, panel);
        setColour (TextButton::textColourOffId, foreground);
        setColour (TextButton::textColourOnId, background);
        setColour (PopupMenu::backgroundColourId, panel);
        setColour (PopupMenu::textColourId, foreground);
        setColour (PopupMenu::highlightedBackgroundColourId, teal);
        setColour (PopupMenu::highlightedTextColourId, background);
        setColour (Slider::textBoxBackgroundColourId, panel);
        setColour (Slider::textBoxOutlineColourId, edge);
        setColour (Slider::textBoxTextColourId, foreground);
        setColour (Slider::trackColourId, teal);
        setColour (Slider::backgroundColourId, edge);
        setColour (Slider::thumbColourId, foreground);
    }

    Font getTextButtonFont (TextButton&, int) override { return font (13.0f, true); }
    Font getComboBoxFont (ComboBox&) override { return font (13.0f, true); }
    Font getLabelFont (Label&) override { return font (13.0f); }
    void drawButtonBackground (Graphics& g, Button& button, const Colour& base,
                               bool hovered, bool pressed) override
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (pressed ? base.brighter (0.24f) : hovered ? base.brighter (0.12f) : base);
        g.fillRoundedRectangle (bounds, 7.0f);
        g.setColour (button.hasKeyboardFocus (false) ? teal : edge);
        g.drawRoundedRectangle (bounds, 7.0f, 1.0f);
    }
};

class Editor::ExportButton final : public TextButton
{
public:
    explicit ExportButton (Editor& owner) : TextButton ("Export MIDI"), editor (owner)
    {
        setTooltip ("Click to save as a MIDI file. Drag to drop the progression on a DAW track.");
    }

    void mouseDown (const MouseEvent& event) override
    {
        startedDrag = false;
        TextButton::mouseDown (event);
    }

    void mouseDrag (const MouseEvent& event) override
    {
        if (! startedDrag && event.getDistanceFromDragStart() >= 7)
        {
            startedDrag = true;
            setState (buttonNormal);
            editor.dragMidi (*this);
        }
    }

    void mouseUp (const MouseEvent& event) override
    {
        if (! startedDrag)
            TextButton::mouseUp (event);
    }

private:
    Editor& editor;
    bool startedDrag = false;
};

class Editor::Pad final : public Button, public DragAndDropTarget
{
public:
    Pad (Editor& owner, int id) : Button ("Chord pad"), editor (owner), index (id)
    {
        setMouseClickGrabsKeyboardFocus (false);
    }

    void paintButton (Graphics& g, bool hovered, bool) override
    {
        const auto progression = index < padCount;
        const auto chord = editor.chordFor (index);
        const auto pressed = holding && ! dragged;
        const auto playing = progression && ((editor.engine.getPlayingPads() >> index) & 1u) != 0;
        const auto selected = progression && editor.selectedPad == index;
        const auto highlighted = dropOver || editor.fileTarget == index;
        const auto accent = progression ? amber : teal;
        const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (playing || pressed ? accent : hovered ? panelBright : progression ? panel : panelBright);
        g.fillRoundedRectangle (bounds, 9.0f);
        g.setColour (highlighted ? teal : selected || playing ? accent : edge);
        g.drawRoundedRectangle (bounds, 9.0f, highlighted ? 2.5f : selected ? 1.7f : 1.0f);

        const auto ink = playing || pressed ? background : foreground;
        const auto secondary = playing || pressed ? background : muted;
        const auto label = chord == 0 ? "+" : chordName (chord);
        if (progression)
        {
            const auto top = getLocalBounds().reduced (9, 0).removeFromTop (26);
            drawText (g, String::charToString (keys[index]), top, 12.0f, secondary, Justification::centredLeft, true);
            drawText (g, noteName (editor.engine.triggerBase.load() + index, false), top,
                      11.0f, secondary, Justification::centredRight);
            drawText (g, label, getLocalBounds().reduced (5, 0).withTrimmedTop (22).withTrimmedBottom (11),
                      chord == 0 ? 25.0f : 20.0f, chord == 0 ? secondary : ink, Justification::centred, true);
        }
        else
        {
            const auto interior = getLocalBounds().reduced (12, 0);
            drawText (g, degrees[(index - padCount) % 7], interior, 11.0f, secondary, Justification::centredLeft, true);
            drawText (g, label, interior.withTrimmedLeft (25), 17.0f, ink, Justification::centred, true);
        }
    }

    void mouseDown (const MouseEvent& event) override
    {
        if (event.mods.isPopupMenu())
        {
            if (index < padCount)
                editor.showPadMenu (*this, index);
            return;
        }
        if (! event.mods.isLeftButtonDown())
            return;
        editor.grabKeyboardFocus();
        dragged = false;
        holding = true;
        if (index < padCount && (editor.chordFor (index) == 0 || event.mods.isShiftDown()))
            editor.selectedPad = index;
        else if (! (index < padCount && editor.engine.latch.load()))
            editor.playPad (index, true);
        repaint();
    }

    void mouseDrag (const MouseEvent& event) override
    {
        if (holding && ! dragged && editor.chordFor (index) != 0 && event.getDistanceFromDragStart() >= 6)
        {
            dragged = true;
            if (index >= padCount || ! editor.engine.latch.load())
                editor.playPad (index, false);
            editor.startDragging (index, this, ScaledImage(), false, nullptr, &event.source);
            repaint();
        }
    }

    void mouseUp (const MouseEvent& event) override
    {
        if (! std::exchange (holding, false))
            return;
        const auto latchMode = index < padCount && editor.engine.latch.load();
        if (! dragged && event.mods.isShiftDown() && index >= padCount && editor.selectedPad >= 0)
        {
            editor.engine.setPad (editor.selectedPad, editor.chordFor (index));
            editor.updateStatus ("Chord copied to pad " + String (editor.selectedPad + 1) + ".");
        }
        if (! dragged && latchMode && ! event.mods.isShiftDown())
            editor.playPad (index, true);
        else if (! latchMode)
            editor.playPad (index, false);
        repaint();
    }

    bool isInterestedInDragSource (const SourceDetails& details) override
    {
        return index < padCount && details.description.isInt()
            && isPositiveAndBelow (static_cast<int> (details.description), padCount + paletteCount);
    }

    void itemDragEnter (const SourceDetails&) override { dropOver = true; repaint(); }
    void itemDragExit (const SourceDetails&) override { dropOver = false; repaint(); }
    void itemDropped (const SourceDetails& details) override
    {
        dropOver = false;
        editor.dropChord (static_cast<int> (details.description), index, ModifierKeys::getCurrentModifiers().isAltDown());
        repaint();
    }

private:
    Editor& editor;
    const int index;
    bool holding = false, dragged = false, dropOver = false;
};

Editor::Editor (Processor& p) : AudioProcessorEditor (p), engine (p), theme (std::make_unique<Theme>())
{
    setLookAndFeel (theme.get());
    setWantsKeyboardFocus (true);
    setFocusContainerType (FocusContainerType::keyboardFocusContainer);
    for (int i = 0; i < static_cast<int> (pads.size()); ++i)
    {
        auto& pad = pads[static_cast<size_t> (i)];
        pad = std::make_unique<Pad> (*this, i);
        pad->onClick = [this, i]
        {
            playPad (i, true);
            if (i >= padCount || ! engine.latch.load())
                playPad (i, false);
        };
        addAndMakeVisible (*pad);
    }

    exportButton = std::make_unique<ExportButton> (*this);
    for (auto* control : { static_cast<Component*> (&keyBox), static_cast<Component*> (&scaleBox),
                           static_cast<Component*> (&presetBox), static_cast<Component*> (&loadPreset),
                           static_cast<Component*> (&savePreset), static_cast<Component*> (&importButton),
                           static_cast<Component*> (exportButton.get()), static_cast<Component*> (&modeButton),
                           static_cast<Component*> (&stopButton), static_cast<Component*> (&trigger),
                           static_cast<Component*> (&strum) })
        addAndMakeVisible (*control);

    for (int note = 0; note < 12; ++note)
        keyBox.addItem (noteName (note, false), note + 1);
    keyBox.setTitle ("Key");
    scaleBox.setTitle ("Scale");
    scaleBox.addItemList (scaleNames(), 1);
    presetBox.addItemList (factoryNames(), 1);
    presetBox.setTextWhenNothingSelected ("Factory presets");
    keyBox.onChange = [this] { engine.key.store (keyBox.getSelectedItemIndex()); repaint(); };
    scaleBox.onChange = [this] { engine.scale.store (scaleBox.getSelectedItemIndex()); repaint(); };
    presetBox.onChange = [this]
    {
        const auto index = presetBox.getSelectedItemIndex();
        if (index >= 0)
        {
            engine.setBank (factoryBank (index, engine.key.load()));
            updateStatus (factoryNames()[index] + " loaded in " + noteName (engine.key.load(), false) + ".");
            presetBox.setSelectedId (0, dontSendNotification);
        }
    };

    trigger.setTitle ("First trigger MIDI note");
    trigger.setSliderStyle (Slider::LinearHorizontal);
    trigger.setTextBoxStyle (Slider::TextBoxLeft, false, 42, 26);
    trigger.setRange (0.0, 116.0, 1.0);
    trigger.onValueChange = [this] { engine.triggerBase.store (roundToInt (trigger.getValue())); };
    strum.setTitle ("Strum milliseconds per note");
    strum.setSliderStyle (Slider::LinearHorizontal);
    strum.setTextBoxStyle (Slider::TextBoxLeft, false, 58, 26);
    strum.setRange (0.0, 45.0, 1.0);
    strum.setTextValueSuffix (" ms");
    strum.onValueChange = [this] { engine.strumMs.store (roundToInt (strum.getValue())); };
    modeButton.onClick = [this]
    {
        engine.latch.store (! engine.latch.load());
        modeButton.setButtonText (engine.latch.load() ? "Latch" : "Gate");
    };
    stopButton.onClick = [this] { engine.stop(); updateStatus ("Notes released."); };
    loadPreset.onClick = [this] { chooseFile (FileAction::loadPreset); };
    savePreset.onClick = [this] { chooseFile (FileAction::savePreset); };
    importButton.onClick = [this] { chooseFile (FileAction::importMidi); };
    exportButton->onClick = [this] { chooseFile (FileAction::exportMidi); };

    syncControls();
    setSize (1020, 452);
    setResizable (true, true);
    setResizeLimits (900, 420, 1440, 684);
    startTimerHz (24);
}

Editor::~Editor()
{
    stopTimer();
    // Release editor-controlled gate notes before the window closes.
    for (int index = 0; index < padCount + paletteCount; ++index)
        engine.playFromEditor (index, 0, false);
    setLookAndFeel (nullptr);
}

void Editor::paint (Graphics& g)
{
    const auto area = getLocalBounds();
    g.fillAll (background);
    g.setGradientFill (ColourGradient (Colour (0xff203743), 0.0f, 0.0f, background,
                                       0.0f, 148.0f, false));
    g.fillRect (area.withHeight (148));
    g.setColour (edge);
    g.drawHorizontalLine (70, 22.0f, static_cast<float> (getWidth() - 22));
    g.drawHorizontalLine (getHeight() - 46, 22.0f, static_cast<float> (getWidth() - 22));

    drawText (g, "Aurora Chords", { 22, 11, 248, 43 }, 29.0f, foreground, Justification::centredLeft, true);
    drawText (g, "Performance bank", { 22, 82, 230, 25 }, 18.0f, amber, Justification::centredLeft, true);
    const auto firstTrigger = engine.triggerBase.load();
    drawText (g, "Keys 1 through =   /   MIDI " + String (firstTrigger) + "-" + String (firstTrigger + padCount - 1),
              { 220, 83, getWidth() - 610, 25 }, 13.0f, muted);
    drawText (g, "Trigger start", { getWidth() - 395, 82, 76, 25 }, 12.0f, muted);
    drawText (g, "Strum", { getWidth() - 237, 82, 43, 25 }, 12.0f, muted);
    const auto paletteY = pads[padCount]->getY();
    drawText (g, "Chord palette", { 22, paletteY - 36, 175, 25 }, 18.0f, teal, Justification::centredLeft, true);
    drawText (g, "Triads", { 22, paletteY, 75, pads[padCount]->getHeight() }, 13.0f, muted);
    drawText (g, "Sevenths", { 22, pads[padCount + 7]->getY(), 75, pads[padCount + 7]->getHeight() }, 13.0f, muted);
    drawText (g, status, { 22, getHeight() - 44, getWidth() - 322, 40 }, 13.0f, muted);
    if (fileTarget != -2)
    {
        g.setColour (teal.withAlpha (0.8f));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (2.0f), 10.0f, 2.0f);
    }
}

void Editor::resized()
{
    auto toolbar = Rectangle<int> (getWidth() - 562, 19, 540, 33);
    keyBox.setBounds (toolbar.removeFromLeft (59));
    toolbar.removeFromLeft (7);
    scaleBox.setBounds (toolbar.removeFromLeft (136));
    toolbar.removeFromLeft (15);
    presetBox.setBounds (toolbar.removeFromLeft (130));
    toolbar.removeFromLeft (7);
    loadPreset.setBounds (toolbar.removeFromLeft (89));
    toolbar.removeFromLeft (7);
    savePreset.setBounds (toolbar.removeFromLeft (89));

    trigger.setBounds (getWidth() - 316, 82, 70, 26);
    strum.setBounds (getWidth() - 192, 82, 92, 26);
    modeButton.setBounds (getWidth() - 90, 82, 68, 26);
    auto live = Rectangle<int> (22, 116, getWidth() - 44, jlimit (72, 130, (getHeight() - 220) / 2));
    const auto bankBottom = live.getBottom();
    for (int i = 0; i < padCount; ++i)
        pads[static_cast<size_t> (i)]->setBounds (live.removeFromLeft ((live.getWidth() + padCount - i - 1) / (padCount - i))
                                                    .withTrimmedRight (i == padCount - 1 ? 0 : 6));

    const auto paletteHeight = (getHeight() - bankBottom - 102) / 2;
    for (int row = 0; row < 2; ++row)
    {
        auto line = Rectangle<int> (100, bankBottom + 43 + row * (paletteHeight + 7), getWidth() - 122, paletteHeight);
        for (int i = 0; i < 7; ++i)
            pads[static_cast<size_t> (padCount + row * 7 + i)]->setBounds (
                line.removeFromLeft ((line.getWidth() + 6 - i) / (7 - i)).withTrimmedRight (i == 6 ? 0 : 7));
    }
    stopButton.setBounds (getWidth() - 290, getHeight() - 38, 55, 29);
    importButton.setBounds (getWidth() - 228, getHeight() - 38, 96, 29);
    exportButton->setBounds (getWidth() - 125, getHeight() - 38, 103, 29);
}

void Editor::syncControls()
{
    keyBox.setSelectedId (engine.key.load() + 1, dontSendNotification);
    scaleBox.setSelectedId (engine.scale.load() + 1, dontSendNotification);
    trigger.setValue (engine.triggerBase.load(), dontSendNotification);
    strum.setValue (engine.strumMs.load(), dontSendNotification);
    modeButton.setButtonText (engine.latch.load() ? "Latch" : "Gate");
}

void Editor::timerCallback()
{
    keyStateChanged (false);
    if (! trigger.isMouseButtonDown() && ! strum.isMouseButtonDown())
        syncControls();
    for (size_t index = 0; index < pads.size(); ++index)
    {
        auto& pad = *pads[index];
        const auto chord = chordFor (static_cast<int> (index));
        StringArray notes;
        for (int note = 0; note < noteCount (chord); ++note)
            notes.add (noteName (noteAt (chord, note)));
        const auto title = chord == 0 ? "Empty pad " + String (index + 1) : chordName (chord);
        if (pad.getTitle() != title)
            pad.setTitle (title);
        pad.setTooltip (notes.joinIntoString ("  "));
    }
    repaint();
}

bool Editor::keyPressed (const KeyPress& press)
{
    if (press.getKeyCode() == KeyPress::escapeKey)
    {
        engine.stop();
        return true;
    }
    if (press.getModifiers().isCommandDown() || press.getModifiers().isCtrlDown() || press.getModifiers().isAltDown())
        return false;
    for (int index = 0; index < padCount; ++index)
        if (press.getKeyCode() == keys[index])
        {
            auto& down = keysDown[static_cast<size_t> (index)];
            if (! std::exchange (down, true))
                playPad (index, true);
            return true;
        }
    return false;
}

bool Editor::keyStateChanged (bool)
{
    bool changed = false;
    for (int index = 0; index < padCount; ++index)
    {
        auto& down = keysDown[static_cast<size_t> (index)];
        if (down && (! hasKeyboardFocus (true) || ! KeyPress::isKeyCurrentlyDown (keys[index])))
        {
            down = false;
            playPad (index, false);
            changed = true;
        }
    }
    return changed;
}

Chord Editor::chordFor (int index) const
{
    return index < padCount ? engine.getPad (index)
                            : paletteChord (engine.key.load(), engine.scale.load(), index - padCount);
}

void Editor::playPad (int index, bool down)
{
    if (down && index < padCount)
        selectedPad = index;
    engine.playFromEditor (index, down ? chordFor (index) : 0, down);
}

void Editor::dropChord (int source, int target, bool copy)
{
    if (source == target)
        return;
    const auto chord = chordFor (source);
    if (chord == 0)
        return;
    if (source < padCount && ! copy)
        engine.setPad (source, engine.getPad (target));
    engine.setPad (target, chord);
    selectedPad = target;
    updateStatus (chordName (chord) + " on pad " + String (target + 1) + ".");
}

void Editor::showPadMenu (Pad& pad, int index)
{
    selectedPad = index;
    const auto chord = engine.getPad (index);
    PopupMenu menu;
    menu.addItem (1, "Edit MIDI notes…");
    menu.addSeparator();
    menu.addItem (2, "Invert up", noteCount (chord) > 1);
    menu.addItem (3, "Invert down", noteCount (chord) > 1);
    menu.addItem (4, "Octave up", chord != 0);
    menu.addItem (5, "Octave down", chord != 0);
    menu.addSeparator();
    menu.addItem (6, "Clear pad", chord != 0);
    Component::SafePointer<Editor> safe (this);
    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (&pad), [safe, index] (int choice)
    {
        if (safe == nullptr || choice == 0)
            return;
        auto& p = safe->engine;
        const auto current = p.getPad (index);
        if (choice == 1)
        {
            if (safe->noteDialog != nullptr)
                return;
            safe->noteDialog = std::make_unique<AlertWindow> ("Edit pad " + String (index + 1),
                "Enter up to eight MIDI note numbers (0–127), separated by spaces or commas.",
                MessageBoxIconType::NoIcon, safe.getComponent());
            auto* dialog = safe->noteDialog.get();
            StringArray notes;
            for (int i = 0; i < noteCount (current); ++i)
                notes.add (String (noteAt (current, i)));
            dialog->addTextEditor ("notes", notes.joinIntoString (" "), "MIDI notes");
            dialog->addButton ("Apply", 1, KeyPress (KeyPress::returnKey));
            dialog->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
            dialog->enterModalState (true, ModalCallbackFunction::create ([safe, dialog, index] (int result)
            {
                if (safe == nullptr)
                    return;
                MessageManager::callAsync ([safe] { if (safe != nullptr) safe->noteDialog.reset(); });
                if (result != 1)
                    return;
                auto tokens = StringArray::fromTokens (dialog->getTextEditorContents ("notes"), ", \t", {});
                tokens.removeEmptyStrings();
                std::vector<int> pitches;
                for (const auto& token : tokens)
                {
                    if (! token.containsOnly ("0123456789") || token.length() > 3
                        || token.getIntValue() > 127 || pitches.size() == maxNotes)
                    {
                        safe->updateStatus ("Use up to eight MIDI note numbers from 0 to 127.");
                        return;
                    }
                    pitches.push_back (token.getIntValue());
                }
                safe->engine.setPad (index, makeChord (std::move (pitches)));
                safe->updateStatus ("Pad " + String (index + 1) + " updated.");
            }));
            return;
        }
        if (choice == 2 || choice == 3)
            p.setPad (index, invert (current, choice == 2 ? 1 : -1));
        if (choice == 4 || choice == 5)
            p.setPad (index, transpose (current, choice == 4 ? 12 : -12));
        if (choice == 6)
            p.setPad (index, 0);
        safe->updateStatus ("Pad " + String (index + 1) + " updated.");
    });
}

void Editor::dragMidi (Component& source)
{
    const auto transfer = std::make_shared<TemporaryFile> (".mid");
    if (! writeMidi (transfer->getFile(), engine.getBank()))
    {
        updateStatus ("Fill at least one pad to drag a progression.");
        return;
    }
    const auto success = performExternalDragDropOfFiles ({ transfer->getFile().getFullPathName() }, false, &source,
        [transfer] { Timer::callAfterDelay (10000, [transfer] {}); });
    if (! success)
        updateStatus ("Drag unavailable. Click Export MIDI to save a file.");
}

void Editor::chooseFile (FileAction action)
{
    if (chooser != nullptr)
        return;

    const auto isMidi = action == FileAction::importMidi || action == FileAction::exportMidi;
    const auto isSave = action == FileAction::exportMidi || action == FileAction::savePreset;
    const auto extension = isMidi ? ".mid" : ".aurora";
    const auto wildcard = isMidi && ! isSave ? "*.mid;*.midi" : String ("*") + extension;
    const auto title = action == FileAction::importMidi ? "Import MIDI progression"
                       : action == FileAction::exportMidi ? "Export progression as MIDI"
                       : action == FileAction::loadPreset ? "Load Aurora preset" : "Save Aurora preset";
    const auto directory = File::getSpecialLocation (File::userDocumentsDirectory);
    const auto initialFile = isSave ? directory.getChildFile (String ("Aurora Chords") + extension) : directory;
    chooser = std::make_unique<FileChooser> (title, initialFile, wildcard);
    const auto flags = FileBrowserComponent::canSelectFiles | (isSave
        ? FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting
        : FileBrowserComponent::openMode);
    Component::SafePointer<Editor> safe (this);
    chooser->launchAsync (flags, [safe, action, extension, isSave] (const FileChooser& completed)
    {
        if (safe == nullptr)
            return;
        const auto result = completed.getResult();
        if (result != File())
        {
            const auto file = isSave && result.getFileExtension().isEmpty() ? result.withFileExtension (extension) : result;
            switch (action)
            {
                case FileAction::importMidi: safe->importMidi (file, -1); break;
                case FileAction::exportMidi:
                    safe->updateStatus (writeMidi (file, safe->engine.getBank()) ? "Exported " + file.getFileName() + "."
                                                                                   : "MIDI export failed. Fill a pad and choose a writable folder.");
                    break;
                case FileAction::loadPreset:
                    if (file.getSize() <= 65536 && safe->engine.restoreState (XmlDocument::parse (file).get()))
                        safe->updateStatus (file.getFileNameWithoutExtension() + " loaded.");
                    else
                        safe->updateStatus ("This file is not a valid Aurora preset.");
                    break;
                case FileAction::savePreset:
                    safe->updateStatus (safe->engine.makeState()->writeTo (file) ? "Saved " + file.getFileName() + "."
                                                                                   : "Could not save preset.");
                    break;
            }
        }
        MessageManager::callAsync ([safe] { if (safe != nullptr) safe->chooser.reset(); });
    });
}

bool Editor::isInterestedInFileDrag (const StringArray& files)
{
    return files.size() == 1 && File (files[0]).hasFileExtension ("mid;midi");
}

int Editor::padAt (Point<int> point) const
{
    for (int index = 0; index < padCount; ++index)
        if (pads[static_cast<size_t> (index)]->getBounds().contains (point))
            return index;
    return -1;
}

void Editor::fileDragMove (const StringArray&, int x, int y) { fileTarget = padAt ({ x, y }); repaint(); }
void Editor::fileDragExit (const StringArray&) { fileTarget = -2; repaint(); }

void Editor::filesDropped (const StringArray& files, int x, int y)
{
    fileDragExit (files);
    if (isInterestedInFileDrag (files))
        importMidi (File (files[0]), padAt ({ x, y }));
}

void Editor::importMidi (const File& file, int target)
{
    const auto imported = readMidi (file);
    if (imported.count == 0)
    {
        updateStatus ("No pitched MIDI notes found.");
        return;
    }
    const auto start = jmax (0, target);
    auto bank = target < 0 ? Bank {} : engine.getBank();
    const auto count = jmin (padCount - start, imported.count);
    for (int index = 0; index < count; ++index)
        bank[static_cast<size_t> (start + index)] = imported.chords[static_cast<size_t> (index)];
    engine.setBank (bank);
    selectedPad = start;
    updateStatus ("Imported " + String (count) + (count == 1 ? " chord" : " chords")
                  + (imported.truncated || count < imported.count ? ". Bank capacity reached." : "."));
}

void Editor::updateStatus (String text) { status = std::move (text); repaint(); }
}
