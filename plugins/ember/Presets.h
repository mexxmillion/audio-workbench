#pragma once
// Included after Instrument. Disk operations are confined to the editor thread.
struct SoundEntry {
    String name, category;
    int factory = -1;
    File file;
    Patch data{};
};
struct PresetBrowser : Component, ListBoxModel {
    Instrument &synth;
    File root;
    std::vector<SoundEntry> library;
    std::vector<int> rows;
    StringArray categories{"Bass", "Keys",  "Pads",     "Leads", "Brass", "Plucks",
                           "Arps", "Bells", "Textures", "Init",  "Other"};
    static constexpr int tags[] = {1, 2, 0, 6, 5, 4, 6, 2, 6, 9, 1, 2, 4, 3, 3, 7};
    static_assert(std::size(tags) == presetCount);
    int filter = 0;
    ComboBox source, tag;
    TextEditor query, title;
    ListBox list{"Ember presets", this};
    TextButton load{"Load"}, save{"Save preset"}, exportSound{"Export..."}, open{"Import..."}, folder{"Show folder"}, refresh{"Refresh"};
    TextButton filters[12];
    Label status;
    std::unique_ptr<FileChooser> chooser;
    std::function<void(const SoundEntry &)> recalled;
    std::function<void()> changed;
    File confirm;
    String confirmName;
    static File location() {
        return File::getSpecialLocation(File::userMusicDirectory).getChildFile("Ember/Presets");
    }
    explicit PresetBrowser(Instrument &ins, File directory = location()) : synth(ins), root(directory) {
        for (auto *e : {&query, &title}) {
            addAndMakeVisible(*e);
            e->setFont(Font(FontOptions(16.f)));
            e->setJustification(Justification::centredLeft);
            e->setIndents(10, 4);
            e->setColour(TextEditor::backgroundColourId, ink);
            e->setColour(TextEditor::textColourId, cream);
            e->setColour(TextEditor::outlineColourId, Colour(0xff514d47));
            e->setColour(TextEditor::focusedOutlineColourId, copper);
            e->setInputRestrictions(64);
        }
        query.setTextToShowWhenEmpty("Search presets", Colours::grey);
        title.setTextToShowWhenEmpty("Name your sound", Colours::grey);
        query.onTextChange = [this] { rebuild(); };
        query.onReturnKey = [this] {
            if (rows.size() == 1)
                loadRow(0);
        };
        title.onTextChange = [this] { cancelReplace(); };
        addAndMakeVisible(source);
        source.addItemList({"All banks", "Factory", "User"}, 1);
        source.setSelectedId(1, dontSendNotification);
        source.onChange = [this] { rebuild(); };
        addAndMakeVisible(tag);
        tag.addItemList(categories, 1);
        tag.setSelectedId(1, dontSendNotification);
        tag.onChange = [this] { cancelReplace(); };
        for (int i = 0; i <= categories.size(); i++) {
            auto &b = filters[i];
            addAndMakeVisible(b);
            b.setButtonText(i ? categories[i - 1] : "All sounds");
            b.onClick = [this, i] {
                filter = i;
                rebuild();
            };
        }
        for (auto *b : {&load, &save, &open, &exportSound, &folder, &refresh})
            addAndMakeVisible(b);
        addAndMakeVisible(status);
        status.setColour(Label::textColourId, sage);
        status.setJustificationType(Justification::centredLeft);
        status.setFont(silk(13.f,.02f));
        addAndMakeVisible(list);
        list.setColour(ListBox::backgroundColourId, ink);
        list.setRowHeight(34);
        list.setMultipleSelectionEnabled(false);
        list.setTitle("Preset results");
        load.onClick = [this] { loadRow(list.getSelectedRow()); };
        save.onClick = [this] { storeSound(title.getText(), tag.getText(), snapshot()); };
        refresh.onClick = [this] { scan(); };
        folder.onClick = [this] {
            if (root.createDirectory().wasOk())
                root.revealToUser();
            else
                message("Cannot open the preset folder.");
        };
        exportSound.onClick=[this]{
            auto name=title.getText().trim(),category=tag.getText();
            if(!validName(name)||!categories.contains(category)){message("Enter a valid name and category.");return;}
            chooser=std::make_unique<FileChooser>("Export Ember preset",File::getSpecialLocation(File::userMusicDirectory).getChildFile(name+".ember"),"*.ember");
            chooser->launchAsync(FileBrowserComponent::canSelectFiles|FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting,
                [safe=Component::SafePointer<PresetBrowser>(this),name,category,data=snapshot()](const FileChooser &fc){
                    auto f=fc.getResult();if(!safe||f==File())return;
                    if(f!=f.withFileExtension(".ember")&&f.withFileExtension(".ember").exists()){
                        safe->message("Choose the existing .ember file to replace it.");return;
                    }
                    safe->message(safe->writeSound(f.withFileExtension(".ember"),name,category,data)?"Preset exported.":"Export failed.");
                });
        };
        open.onClick = [this] {
            chooser = std::make_unique<FileChooser>("Load an Ember preset", root, "*.ember");
            chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                                 [safe = Component::SafePointer<PresetBrowser>(this)](const FileChooser &fc) {
                                     auto f = fc.getResult();
                                     if (safe && f != File())
                                         safe->loadFile(f);
                                 });
        };
        scan();
    }
    ~PresetBrowser() override { list.setModel(nullptr); }
    Patch snapshot() const {
        Patch p{};
        for (int i = 0; i < Count; i++)
            p[i] = synth.values[i]->load();
        return p;
    }
    void message(String s) { status.setText(s, dontSendNotification); }
    void cancelReplace() {
        confirm = File();
        confirmName.clear();
        save.setButtonText("Save preset");
        message({});
    }
    bool validName(const String &s) const {
        return s.isNotEmpty() && s.length() <= 64 && !s.containsAnyOf("\r\n\t/\\:") && s != "." && s != "..";
    }
    bool read(const File &f, SoundEntry &out) const {
        if (!f.existsAsFile() || f.getSize() > 512 * 1024)
            return false;
        auto doc = JSON::parse(f.loadFileAsString());
        if (!doc.isObject() || !doc["name"].isString() || !doc["category"].isString() || !doc["version"].isInt() ||
            doc["format"].toString() != "EmberPreset" || (int(doc["version"]) < 1 || int(doc["version"]) > 10))
            return false;
        SoundEntry item;
        item.file = f;
        item.name = doc["name"].toString().trim();
        item.category = doc["category"].toString();
        if (!validName(item.name) || !categories.contains(item.category))
            return false;
        auto values = doc["values"];
        if (!values.isObject())
            return false;
        for (int i = 0; i < Count; i++) {
            if ((i>=MpeZone && int(doc["version"])<10) || (i >= PitchDepth && int(doc["version"]) == 1) || (i>=PressureCut && int(doc["version"])<3)
                || (i >= VelocityPitch && int(doc["version"]) < 4)
                || (i >= MixPitch && int(doc["version"]) < 5) || (i >= DirtModel && int(doc["version"]) < 6)
                || (i >= ChorusModel && int(doc["version"]) < 9)
                || (i >= AuxSustain && int(doc["version"]) < 8)
                || (i >= PitchEnv && int(doc["version"]) < 7)) {
                item.data[i] = specs[i].init;
                continue;
            }
            auto v = values.getDynamicObject()->getProperty(Identifier(idFor(i)));
            if (!(v.isDouble() || v.isInt() || v.isInt64()))
                return false;
            double x = v;
            auto spec = specs[i];
            if (!std::isfinite(x) || x < spec.lo - .00001 || x > spec.hi + .00001)
                return false;
            if ((spec.options || i>=SeqEnable) && x != std::floor(x))
                return false;
            item.data[i] = jlimit(spec.lo, spec.hi, float(x));
        }
        if (int(doc["version"]) == 7) {
            item.data[PitchCRoute] = 5;
            item.data[AuxRelease] = 0;
        }
        out = std::move(item);
        return true;
    }
    void scan() {
        cancelReplace();
        library.clear();
        for (int i = 0; i < presetCount; i++)
            library.push_back({names[i], categories[tags[i]], i, {}, preset(i)});
        int skipped = 0;
        for (auto f : root.findChildFiles(File::findFiles, false, "*.ember")) {
            SoundEntry item;
            if (!f.isSymbolicLink() && read(f, item))
                library.push_back(std::move(item));
            else
                skipped++;
        }
        std::sort(library.begin() + presetCount, library.end(),
                  [](auto &a, auto &b) { return a.name.compareNatural(b.name) < 0; });
        rebuild();
        if (changed)
            changed();
        if (skipped)
            message(String(skipped) + " unreadable file(s) skipped.");
    }
    void updateFields(String name, String category) {
        cancelReplace();
        title.setText(name, false);
        tag.setSelectedId(categories.contains(category) ? categories.indexOf(category) + 1 : categories.size(),
                          dontSendNotification);
        repaint();
    }
    bool writeSound(File f,String name,String category,const Patch &data){
        var doc(new DynamicObject()), values(new DynamicObject());
        doc.getDynamicObject()->setProperty("format", "EmberPreset");
        doc.getDynamicObject()->setProperty("version", 10);
        doc.getDynamicObject()->setProperty("name", name);
        doc.getDynamicObject()->setProperty("category", category);
        for (int i = 0; i < Count; i++)
            values.getDynamicObject()->setProperty(idFor(i), double(data[i]));
        doc.getDynamicObject()->setProperty("values", values);
        TemporaryFile tmp(f);
        SoundEntry test;
        if (!tmp.getFile().replaceWithText(JSON::toString(doc, false, 16)) || !read(tmp.getFile(), test) ||
            !tmp.overwriteTargetFileWithTemporary()) {
            return false;
        }
        return true;
    }
    void storeSound(String name, String category, const Patch &data) {
        name = name.trim();
        if (!validName(name) || !categories.contains(category)) {
            message("Enter a valid name and category.");
            return;
        }
        if (root.createDirectory().failed()) {
            message("Cannot write to Music/Ember/Presets.");
            return;
        }
        File f;
        for (auto file : root.findChildFiles(File::findFiles, false, "*.ember")) {
            SoundEntry item;
            if (!file.isSymbolicLink() && read(file, item) && item.name.equalsIgnoreCase(name) &&
                item.category == category) {
                f = file;
                break;
            }
        }
        if (f != File() && (confirm != f || confirmName != name)) {
            confirm = f;
            confirmName = name;
            save.setButtonText("Replace preset");
            message("Click again to replace your saved copy.");
            return;
        }
        if (f == File())
            f = root.getNonexistentChildFile(File::createLegalFileName(name), ".ember", true);
        if(!writeSound(f,name,category,data)){
            message("Save failed. Check the folder permissions.");return;
        }
        synth.identify(-1, name, category);
        query.setText("", false);
        filter = 0;
        source.setSelectedId(3, dontSendNotification);
        updateFields(name, category);
        scan();
        selectCurrent();
        message("Saved in your User bank.");
    }
    void loadFile(File f) {
        SoundEntry entry;
        if (!read(f, entry)) {
            message("Invalid or incompatible Ember preset.");
            return;
        }
        recalled(entry);
        message(f.getParentDirectory() == root ? "Loaded user preset." : "Loaded file. Save to add it to User.");
    }
    void loadEntry(int index) {
        if (!isPositiveAndBelow(index, int(library.size())))
            return;
        auto item = library[index];
        if (item.factory < 0)
            loadFile(item.file);
        else {
            recalled(item);
            message("Loaded factory preset.");
        }
    }
    void loadRow(int row) {
        if (isPositiveAndBelow(row, int(rows.size())))
            loadEntry(rows[row]);
    }
    int currentIndex() const {
        if (synth.patch >= 0)
            return synth.patch.load();
        auto info = synth.identity();
        for (int i = presetCount; i < int(library.size()); i++)
            if (library[i].name == info.first && library[i].category == info.second)
                return i;
        return -1;
    }
    void selectCurrent() {
        int idx = currentIndex();
        auto it = std::find(rows.begin(), rows.end(), idx);
        if (it != rows.end())
            list.selectRow(int(it - rows.begin()));
        else
            list.deselectAllRows();
        load.setEnabled(list.getSelectedRow() >= 0);
        list.repaint();
    }
    void rebuild() {
        rows.clear();
        auto term = query.getText().trim();
        for (int i = 0; i < int(library.size()); i++) {
            auto &item = library[i];
            int bank = source.getSelectedId();
            if ((bank == 2 && item.factory < 0) || (bank == 3 && item.factory >= 0))
                continue;
            if (filter && categories[filter - 1] != item.category)
                continue;
            if (term.isNotEmpty() && !item.name.containsIgnoreCase(term) &&
                !item.category.containsIgnoreCase(term))
                continue;
            rows.push_back(i);
        }
        for (int i = 0; i <= categories.size(); i++)
            filters[i].setToggleState(i == filter, dontSendNotification);
        list.updateContent();
        selectCurrent();
        list.setVisible(!rows.empty());
        repaint();
    }
    int getNumRows() override { return int(rows.size()); }
    void selectedRowsChanged(int row) override { load.setEnabled(row >= 0); }
    void listBoxItemDoubleClicked(int row, const MouseEvent &) override { loadRow(row); }
    void returnKeyPressed(int row) override { loadRow(row); }
    void paintListBoxItem(int row, Graphics &g, int w, int h, bool selected) override {
        if (!isPositiveAndBelow(row, int(rows.size())))
            return;
        auto &item = library[rows[row]];
        g.fillAll(selected ? Colour(0xff493322) : row % 2 ? Colour(0xff1e1d20) : Colour(0xff17171a));
        if (selected) {
            g.setColour(copper);
            g.fillRect(0, 0, 3, h);
        }
        if (rows[row] == currentIndex()) {
            g.setColour(sage);
            g.fillEllipse(12, 14, 7, 7);
        }
        g.setFont(silk(14.f,.015f));
        g.setColour(selected ? copper : cream);
        g.drawText(item.name, 28, 0, w - 225, h, Justification::centredLeft);
        g.setFont(silk(13.f,.02f));
        g.setColour(Colour(0xffd3c8b9));
        g.drawText(item.category, w - 182, 0, 91, h, Justification::centredLeft);
        g.setColour(item.factory < 0 ? sage : Colour(0xffaea7a0));
        g.drawText(item.factory < 0 ? "User" : "Factory", w - 80, 0, 72, h, Justification::centredLeft);
    }
    void resized() override {
        for (int i = 0; i <= categories.size(); i++)
            filters[i].setBounds(12, 43 + i * 35, 146, 32);
        query.setBounds(192, 12, 330, 34);
        source.setBounds(532, 12, 176, 34);
        list.setBounds(192, 79, 516, 340);
        load.setBounds(192, 429, 120, 36);
        open.setBounds(322, 429, 120, 36);
        exportSound.setBounds(452,429,120,36);
        refresh.setBounds(582, 429, 126, 36);
        title.setBounds(748, 136, 289, 37);
        tag.setBounds(748, 212, 289, 36);
        save.setBounds(748, 268, 289, 40);
        folder.setBounds(748, 401, 289, 37);
        status.setBounds(744, 311, 300, 54);
    }
    void paint(Graphics &g) override {
        auto plate = [&](int x, int w) {
            g.setColour(panel);
            g.fillRoundedRectangle(x, 0, w, 480, 6);
            g.setColour(Colour(0xff534e4c));
            g.drawRoundedRectangle(x + 1, 1, w - 2, 478, 6, 1);
        };
        plate(0, 170);
        plate(178, 544);
        plate(730, 328);
        auto label = [&](String t, int x, int y, int w, Colour col, float size = 14.f) {
            g.setColour(col);
            g.setFont(size == 14.f ? panelHeading() : silk(size * .94f, .035f));
            g.drawText(t, x, y, w, 26, Justification::centredLeft);
        };
        label("CATEGORY", 17, 10, 142, copper, 16);
        label("PRESET   /   " + String(rows.size()), 204, 50, 230, copper);
        label("CATEGORY", 514, 50, 104, copper);
        label("BANK", 617, 50, 90, copper);
        if (rows.empty())
            label("No matching presets", 355, 209, 275, cream, 16);
        label("CURRENT SOUND", 748, 12, 282, sage);
        label(synth.identity().first, 748, 45, 288, cream, 21);
        label("SAVE AS", 748, 106, 282, copper);
        label("CATEGORY", 748, 182, 282, copper);
        label("USER LIBRARY", 748, 368, 270, sage);
        label("~/Music/Ember/Presets", 748, 442, 277, cream, 13);
    }
};
