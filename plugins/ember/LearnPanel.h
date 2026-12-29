// Only intercept mapped control areas. Page keys and the performance keyboard stay live.
struct LearnPanel : Component {
    struct Target {
        Rectangle<int> bounds;
        int id;
    };
    std::vector<Target> targets;
    std::function<void(int, bool)> select;
    MidiLearn &mapping;
    explicit LearnPanel(MidiLearn &m) : mapping(m) { setMouseCursor(MouseCursor::PointingHandCursor); }
    void add(Component &c, int id) {
        if (c.isVisible() && c.isEnabled() && !c.getBounds().isEmpty())
            targets.push_back({getLocalArea(&c, c.getLocalBounds()), id});
    }
    int targetAt(Point<int> p) const {
        for (auto &t : targets)
            if (t.bounds.contains(p))
                return t.id;
        return -1;
    }
    bool hitTest(int x, int y) override { return targetAt({x, y}) >= 0; }
    void mouseDown(const MouseEvent &e) override {
        int id = targetAt(e.getPosition());
        if (id >= 0)
            select(id, e.mods.isPopupMenu() || e.mods.isAltDown());
    }
    void paint(Graphics &g) override {
        for (auto &t : targets) {
            auto rect = t.bounds.reduced(1);
            auto key = mapping.slots[t.id].key.load();
            bool active = mapping.armed == t.id;
            auto colour = active ? copper : phosphor;
            g.setColour(colour.withAlpha(active ? .28f : key ? .18f : .06f));
            g.fillRect(rect);
            g.setColour(colour.withAlpha(active || key ? 1.f : .46f));
            g.drawRect(rect, active ? 2 : 1);
            if (!active && !key)
                continue;
            auto badge = rect.withSizeKeepingCentre(std::min(65, rect.getWidth()), 16);
            g.setColour(ink);
            g.fillRect(badge);
            g.setFont(digits(11));
            g.setColour(colour);
            g.drawFittedText(active ? "LEARN" : String(key / 128) + ":" + String(key % 128), badge,
                             Justification::centred, 1);
        }
    }
};
