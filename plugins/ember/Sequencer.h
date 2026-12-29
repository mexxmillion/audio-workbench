// All edits go through host parameters. Audio owns the clock and only publishes its cursor.
struct StepPanel : Component, private Timer {
    Instrument &s;
    std::function<void(int, float)> set;
    TextButton mode, actions[7], lanes[7], up, down, less, more, shorter, longer;
    ComboBox picks[4];
    const int ids[4]{SeqRoot, SeqScale, SeqDestA, SeqDestB};
    std::unique_ptr<FileChooser> chooser;
    std::function<void()> boundary, undo;
    int cursor = -1, row = -1, last = -1, initial = 0, focusRow = Intensity, centre = 2, paintMode = 0, startY = 0;
    bool erase = false;
    String status;
    uint32 expiry = 0;
    static constexpr int left = 120, top = 74, span = 928, dy = 15, laneTop = 247, laneBottom = 337;
    int get(int i) const { return roundToInt(s.values[i]->load()); }
    static bool included(int i) { return i >= SeqEnable || i == OnArp || (i >= Arp && i <= Sync); }
    Patch snapshot() const {
        Patch p{};
        for (int i = 0; i < Count; i++)
            if (included(i))
                p[i] = s.values[i]->load();
        return p;
    }
    void remember() {
        if (boundary)
            boundary();
    }
    void apply(const Patch &p) {
        for (int i = 0; i < Count; i++)
            if (included(i) && s.values[i]->load() != p[i])
                set(i, p[i]);
        timerCallback();
    }
    bool writePattern(File file) const {
        var doc(new DynamicObject()), data(new DynamicObject());
        auto p = snapshot();
        for (int i = 0; i < Count; i++)
            if (included(i))
                data.getDynamicObject()->setProperty(idFor(i), double(p[i]));
        doc.getDynamicObject()->setProperty("format", "EmberPattern");
        doc.getDynamicObject()->setProperty("version", 1);
        doc.getDynamicObject()->setProperty("values", data);
        return file.replaceWithText(JSON::toString(doc, false, 16));
    }
    bool readPattern(File file) {
        if (!file.existsAsFile() || file.getSize() > 65536)
            return false;
        auto doc = JSON::parse(file.loadFileAsString());
        if (doc["format"].toString() != "EmberPattern" || !doc["version"].isInt() || int(doc["version"]) != 1 ||
            !doc["values"].isObject())
            return false;
        Patch p{};
        for (int i = 0; i < Count; i++)
            if (included(i)) {
                auto v = doc["values"].getDynamicObject()->getProperty(idFor(i));
                if (!v.isDouble() && !v.isInt())
                    return false;
                double x = v;
                if (!std::isfinite(x) || x < specs[i].lo || x > specs[i].hi ||
                    ((integerControl(i) || specs[i].options) && x != std::floor(x)))
                    return false;
                p[i] = float(x);
            }
        remember();
        apply(p);
        return true;
    }
    void files(bool save) {
        chooser = std::make_unique<FileChooser>(save ? "Export pattern" : "Import pattern",
                                                File::getSpecialLocation(File::userMusicDirectory), "*.emberseq");
        chooser->launchAsync(
            FileBrowserComponent::canSelectFiles |
                (save ? FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting
                      : FileBrowserComponent::openMode),
            [safe = SafePointer<StepPanel>(this), save](const FileChooser &fc) {
                auto file = fc.getResult();
                if (!safe || file == File())
                    return;
                if (save && file != file.withFileExtension(".emberseq") &&
                    file.withFileExtension(".emberseq").exists()) {
                    safe->status = "EXISTS";
                    safe->expiry = Time::getMillisecondCounter() + 3000;
                    return;
                }
                bool ok = save ? safe->writePattern(file.withFileExtension(".emberseq")) : safe->readPattern(file);
                safe->status = ok ? (save ? "EXPORTED" : "IMPORTED") : "FILE ERROR";
                safe->expiry = Time::getMillisecondCounter() + 3000;
            });
    }
    void operate(int k) {
        if (k >= 5)
            return files(k == 6);
        if (k == 4) {
            if (undo)
                undo();
            return;
        }
        remember();
        auto backup = snapshot();
        auto p = backup;
        for (int r = 0; r < 9; r++) {
            int n = length(r);
            for (int c = 0; c < n; c++) {
                int id = cellId(c, r);
                if (k < 2)
                    p[id] = backup[cellId((c + (k ? -1 : 1) + n) % n, r)];
                else if (k == 3)
                    p[id] = specs[id].init;
                else if (r == focusRow) {
                    int lo = int(specs[id].lo), hi = int(specs[id].hi);
                    if (r == Shift) {
                        lo = -5;
                        hi = 5;
                    }
                    p[id] = lo + Random::getSystemRandom().nextInt(hi - lo + 1);
                }
            }
        }
        apply(p);
    }
    explicit StepPanel(Instrument &synth) : s(synth) {
        addAndMakeVisible(mode);
        mode.getProperties().set("rocker", true);
        mode.setBounds(4, 6, 136, 31);
        mode.onClick = [this] {
            remember();
            bool enable = !get(SeqEnable) || !get(OnArp) || !get(Arp);
            if (enable) {
                if (!get(Arp))
                    set(Arp, 1);
                set(OnArp, 1);
            }
            set(SeqEnable, enable);
            timerCallback();
        };
        const char *labels[] = {"<", ">", "DICE ROW", "CLEAR", "UNDO", "IMPORT", "EXPORT"};
        int x = 556;
        for (int i = 0; i < 7; i++) {
            auto &b = actions[i];
            addAndMakeVisible(b);
            b.setButtonText(labels[i]);
            int w = i < 2 ? 36 : i == 2 ? 94 : 78;
            b.setBounds(x, 6, w, 31);
            x += w + 3;
            b.onClick = [this, i] { operate(i); };
        }
        actions[4].setEnabled(false);
        for (int j = 0; j < 4; j++) {
            auto &b = picks[j];
            addAndMakeVisible(b);
            b.addItemList(StringArray::fromTokens(specs[ids[j]].options, "|", ""), 1);
            if (j < 2)
                b.setBounds(j ? 334 : 263, 6, j ? 192 : 68, 31);
            else
                b.setBounds(5, 270 + (j - 2) * 35, 110, 29);
            b.onChange = [this, j] {
                remember();
                set(ids[j], picks[j].getSelectedItemIndex());
            };
        }
        const char *titles[] = {"VELOCITY", "LENGTH", "GATE", "CHANCE", "REPEAT", "MOD A", "MOD B"};
        for (int j = 0; j < 7; ++j) {
            auto &b = lanes[j];
            addAndMakeVisible(b);
            b.getProperties().set("selector", true);
            b.setButtonText(titles[j]);
            b.setBounds(left + j * 133, 345, 130, 32);
            b.onClick = [this, j] {
                focusRow = j + Intensity;
                timerCallback();
                if (auto *parent = getParentComponent())
                    parent->repaint();
            };
        }
        for (auto *b : {&up, &down}) {
            addAndMakeVisible(b);
            b->setBounds(8, b == &up ? 80 : 198, 48, 32);
            b->setButtonText(b == &up ? "+5" : "-5");
            b->onClick = [this, b] {
                centre = jlimit(-19, 19, centre + (b == &up ? 5 : -5));
                repaint();
            };
        }
        for (auto b : {&less, &more, &shorter, &longer}) {
            bool main = b == &less || b == &more, inc = b == &more || b == &longer;
            addAndMakeVisible(b);
            b->setButtonText(inc ? "+" : "-");
            b->setBounds(main ? (inc ? 237 : 148) : (inc ? 88 : 5), main ? 6 : 306, main ? 23 : 27,
                         main ? 31 : 26);
            b->onClick = [this, main, inc] {
                remember();
                int id = main ? SeqLength : SeqLoopA + focusRow - LaneA;
                int n = main ? get(SeqLength) : length(focusRow);
                set(id, jlimit(1, 32, n + (inc ? 1 : -1)));
                repaint();
            };
        }
        startTimerHz(30);
    }
    void timerCallback() override {
        if (!isVisible())
            return;
        cursor = s.playStep.load();
        for (int j = 0; j < 7; j++)
            lanes[j].setToggleState(focusRow == j + Intensity, dontSendNotification);
        for (int j = 2; j < 4; j++)
            picks[j].setVisible(focusRow == j + 5);
        shorter.setVisible(focusRow >= LaneA);
        longer.setVisible(focusRow >= LaneA);
        picks[0].setEnabled(get(SeqScale) != 0);
        bool live = get(OnArp) && get(Arp) && get(SeqEnable);
        mode.setToggleState(live, dontSendNotification);
        mode.setButtonText(live ? "STEPS ON" : get(SeqEnable) ? "ARM STEPS" : "STEPS OFF");
        for (int j = 0; j < 4; j++)
            picks[j].setSelectedItemIndex(get(ids[j]), dontSendNotification);
        if (int(Time::getMillisecondCounter() - expiry) > 0)
            status.clear();
        repaint();
    }
    int length(int r) const {
        int n = r >= LaneA && r <= LaneB ? get(SeqLoopA + r - LaneA) : 0;
        return n ? n : get(SeqLength);
    }
    int column(int x, int r = Shift) const {
        return x < left || x >= left + span ? -1 : (x - left) * length(r) / span;
    }
    int edge(int c, int n) const { return left + (c * span + n - 1) / n; }
    int pitchAt(int y) const { return centre + 5 - jlimit(0, 10, (y - top) / dy); }
    void edit(int c, int y, bool fine = false) {
        if (c < 0 || c >= 32 || row < 0 || row > 8)
            return;
        auto assign = [&](int field, int v) {
            int i = cellId(c, field);
            if (get(i) != v)
                set(i, v);
        };
        if (row == Hit)
            assign(Hit, paintMode);
        else if (row == Shift) {
            assign(Hit, paintMode);
            if (!paintMode)
                assign(Shift, pitchAt(y));
        } else {
            auto spec = specs[cellId(c, row)];
            float t = jlimit(0.f, 1.f, (laneBottom - 6 - y) / 78.f);
            int v = roundToInt(spec.lo + t * (spec.hi - spec.lo));
            if (fine)
                v = jlimit(int(spec.lo), int(spec.hi), initial + (startY - y) / 2);
            assign(row, erase ? int(spec.init) : v);
        }
        last = c;
        repaint();
    }
    void mouseDown(const MouseEvent &e) override {
        row = -1;
        last = -1;
        startY = e.y;
        int c = column(e.x, e.y >= laneTop ? focusRow : Shift);
        if (e.y < 44 && e.x >= 151 && e.x < 257) {
            remember();
            row = 9;
            initial = get(SeqLength);
            return;
        }
        if (e.x < left && e.y >= laneTop && focusRow >= LaneA) {
            remember();
            set(SeqLoopA + focusRow - LaneA, 0);
            return;
        }
        if (e.x < left && e.y >= top && e.y < top + 11 * dy) {
            centre = 2;
            repaint();
            return;
        }
        if (c < 0 || c >= 32 || e.y < 46 || e.y > laneBottom)
            return;
        remember();
        erase = e.mods.isRightButtonDown();
        int hit = get(cellId(c));
        if (e.y < top) {
            row = Hit;
            paintMode = erase ? 0 : e.mods.isShiftDown() ? 2 : (hit + 1) % 3;
        } else if (e.y < laneTop) {
            row = Shift;
            paintMode = erase                                           ? 1
                        : e.mods.isShiftDown()                          ? 2
                        : !hit && get(cellId(c, Shift)) == pitchAt(e.y) ? 1
                                                                        : 0;
        } else {
            row = focusRow;
            initial = get(cellId(c, row));
        }
        edit(c, e.y, e.mods.isShiftDown());
    }
    void mouseDrag(const MouseEvent &e) override {
        if (row == 9) {
            set(SeqLength, jlimit(1, 32, initial - e.getDistanceFromDragStartY() / 6));
            return;
        }
        int c = column(e.x, row);
        if (row == Shift && !erase && !e.mods.isShiftDown() && e.getDistanceFromDragStart() > 4)
            paintMode = 0;
        if (last >= 0 && c >= 0 && c < 32 && std::abs(c - last) > 1) {
            int d = c > last ? 1 : -1;
            while (last + d != c)
                edit(last + d, e.y, e.mods.isShiftDown());
        }
        edit(c, e.y, e.mods.isShiftDown());
    }
    void mouseWheelMove(const MouseEvent &e, const MouseWheelDetails &w) override {
        if (!w.deltaY)
            return;
        int c = column(e.x, focusRow), d = w.deltaY > 0 ? 1 : -1;
        if (e.y >= top && e.y < laneTop) {
            centre = jlimit(-19, 19, centre + d);
            repaint();
            return;
        }
        if (e.y >= laneTop && e.y < laneBottom && c >= 0 && c < 16) {
            remember();
            int i = cellId(c, focusRow);
            set(i, jlimit(int(specs[i].lo), int(specs[i].hi), get(i) + d));
        } else if (e.y < 44 && e.x >= 151 && e.x < 257) {
            remember();
            set(SeqLength, jlimit(1, 32, get(SeqLength) + d));
        }
    }
    void paint(Graphics &g) override {
        auto label = [&](String t, int x, int y, int w, int h, Colour col, Font font) {
            g.setColour(col);
            g.setFont(font);
            g.drawText(t, x, y, w, h, Justification::centred);
        };
        auto font = silk(11), num = digits(13);
        int n = get(SeqLength);
        auto signedText = [](int a) { return (a > 0 ? "+" : "") + String(a); };
        g.setColour(ink);
        g.fillRect(151, 6, 104, 31);
        label(status.isEmpty() ? "LEN " + String(n) : status, 171, 6, 66, 31, phosphor,
              status.isEmpty() ? num : silk(9));
        g.setColour(Colour(0xff090e10));
        g.fillRect(4, 45, 1050, 295);
        label("PITCH", 8, 47, 98, 23, copper, font);
        label(get(SeqScale) ? "DEG" : "ST", 8, 130, 48, 24, cream, font);
        label("ZERO", 8, 156, 48, 24, cream.withAlpha(.55f), font);
        for (int j = 0; j < 11; ++j) {
            int v = centre + 5 - j;
            label(signedText(v), 64, top + j * dy, 50, dy, v ? cream.withAlpha(.73f) : copper, num);
        }
        auto accent = focusRow == LaneB ? copper : phosphor;
        label(focusRow >= LaneA ? "TARGET" : lanes[focusRow - Intensity].getButtonText(), 4, 248, 110, 21, accent,
              font);
        if (focusRow >= LaneA)
            label(get(SeqLoopA + focusRow - LaneA) ? String(length(focusRow)) : "LINK", 32, 306, 56, 26, phosphor,
                  num);
        if (focusRow < LaneA) {
            label(focusRow == Duration       ? "x DIV"
                  : focusRow == Articulation ? "% GATE"
                  : focusRow == Repeats      ? "HITS"
                  : focusRow == Intensity    ? "% INPUT"
                                             : "%",
                  4, 276, 110, 24, cream, num);
            label("DRAW", 4, 304, 110, 20, cream.withAlpha(.46f), font);
        }
        label("EDIT", 4, 345, 110, 32, cream, font);
        int pitch = 0;
        for (int c = n - 1; c >= 0; --c)
            if (!get(cellId(c))) {
                pitch = get(cellId(c, Shift));
                break;
            }
        for (int c = 0; c < n; c++) {
            int x = edge(c, n), dx = edge(c + 1, n) - x, i = cellId(c), hit = get(i);
            bool now = c == cursor;
            if (!hit)
                pitch = get(i + Shift);
            label(String(c + 1).paddedLeft('0', 2) + (hit == 2 ? " ~"
                                                      : hit    ? " -"
                                                               : ""),
                  x, 46, dx, 24, now ? phosphor : cream.withAlpha(c % 4 ? .68f : 1.f), num);
            if (now) {
                g.setColour(phosphor);
                g.fillRect(x, 68, dx - 2, 3);
            }
            for (int j = 0; j < 11; ++j) {
                int v = centre + 5 - j;
                g.setColour(now      ? Colour(0xff324c47)
                            : v == 0 ? Colour(0xff41403a)
                                     : Colour(c / 4 % 2 ? 0xff182225 : 0xff202c2f));
                g.fillRect(x, top + j * dy, dx - 2, dy - 1);
            }
            if (hit != 1) {
                int noteRow = centre + 5 - pitch;
                int y = top + dy * jlimit(0, 10, noteRow);
                auto colour = get(i + Intensity) > 105 ? copper : phosphor;
                if (hit == 2) {
                    g.setColour(copper);
                    g.fillRect(x - 2, y + 6, dx, 3);
                } else if (noteRow < 0 || noteRow > 10)
                    label(signedText(pitch), x, y, dx, dy, copper, num);
                else {
                    int hits = get(i + Repeats);
                    float w = (dx - 3.f) / hits;
                    float gate = jlimit(.08f, 1.f, s.values[Gate]->load() * get(i + Articulation) * .01f);
                    for (int k = 0; k < hits; k++) {
                        g.setColour(colour.withAlpha(.35f + .65f * get(i + Probability) / 100.f));
                        g.fillRect(x + 1.f + w * k, y + 2.f, std::max(2.f, gate * w - 1), 10.f);
                    }
                    if (get(cellId((c + 1) % n)) == 2) {
                        g.setColour(copper);
                        int begin = int(w * (hits - 1) + gate * w) - 2;
                        g.fillRect(x + begin, y + 6, dx - begin, 3);
                    }
                }
            }
        }
        int count = length(focusRow);
        int marker = focusRow >= LaneA ? s.laneStep[focusRow - LaneA].load() : cursor;
        for (int c = 0; c < count; ++c) {
            int x = edge(c, count), dx = edge(c + 1, count) - x, i = cellId(c);
            int id = i + focusRow, v = get(id);
            auto spec = specs[id];
            int h = roundToInt(78 * (v - spec.lo) / (spec.hi - spec.lo));
            int zero = focusRow >= LaneA ? 39 : 0;
            g.setColour(Colour(c == marker ? 0xff40574f : 0xff192124));
            g.fillRect(x, laneTop, dx - 2, 90);
            g.setColour(accent.withAlpha(.29f));
            g.fillRect(x + 4, laneBottom - 6 - std::max(h, zero), dx - 10, std::abs(h - zero));
            g.setColour(accent);
            g.fillRect(x + 4, laneBottom - 6 - h, dx - 10, 2);
            String t = focusRow == Duration
                           ? StringArray::fromTokens(specs[i + Duration].options, "|", "")[v] + "x"
                       : focusRow >= LaneA ? signedText(v)
                                           : String(v);
            label(t, x, h > 39 ? laneBottom - 29 : laneTop + 8, dx, 20, cream, dx < 36 ? digits(11) : num);
        }
    }
};
