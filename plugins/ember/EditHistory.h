#pragma once
// UI gestures only. Playback, host automation and incoming CC motion do not
// add history entries or get rolled back with unrelated edits.
struct EditHistory : AudioProcessorParameter::Listener {
    Instrument &s;
    struct Identity {
        int index;
        String name, category;
    };
    struct Delta {
        int id;
        float before, after;
    };
    struct Entry {
        std::vector<Delta> edits;
        Identity oldSound{}, newSound{};
        String oldMap, newMap;
        bool sound = false, map = false;
    };
    std::vector<Entry> done, undone;
    Entry current;
    std::array<bool, Count> touched{};
    unsigned revision;
    bool restoring = false;
    explicit EditHistory(Instrument &synth) : s(synth), revision(s.restoredState.load()) {
        for (int i = 0; i < Count; ++i)
            s.mapping.slots[i].parameter->addListener(this);
    }
    ~EditHistory() override {
        for (auto &slot : s.mapping.slots)
            slot.parameter->removeListener(this);
    }
    Identity identity() {
        auto pair = s.identity();
        return {s.patch.load(), pair.first, pair.second};
    }
    void resetIfLoaded() {
        if (revision == s.restoredState.load())
            return;
        revision = s.restoredState.load();
        current = {};
        touched.fill(false);
        done.clear();
        undone.clear();
    }
    void parameterValueChanged(int, float) override {}
    void parameterGestureChanged(int i, bool begin) override {
        if (!begin || !MessageManager::existsAndIsCurrentThread() || restoring || !isPositiveAndBelow(i, Count))
            return;
        resetIfLoaded();
        if (!touched[i]) {
            touched[i] = true;
            current.edits.push_back({i, s.values[i]->load(), 0});
        }
    }
    void beginSound() {
        commit();
        current.sound = true;
        current.oldSound = identity();
    }
    void bind(int id, int key) {
        commit();
        current.map = true;
        current.oldMap = s.mapping.save();
        s.mapping.bind(id, key);
        commit();
    }
    void commit() {
        if (restoring)
            return;
        resetIfLoaded();
        if (current.edits.empty() && !current.map && !current.sound)
            return;
        for (auto &d : current.edits) {
            d.after = s.values[d.id]->load();
            touched[d.id] = false;
        }
        auto &v = current.edits;
        v.erase(std::remove_if(v.begin(), v.end(), [](auto &d) { return d.before == d.after; }), v.end());
        if (current.sound)
            current.newSound = identity();
        if (current.map)
            current.newMap = s.mapping.save();
        if (!v.empty() || current.oldMap != current.newMap || current.oldSound.index != current.newSound.index ||
            current.oldSound.name != current.newSound.name ||
            current.oldSound.category != current.newSound.category) {
            if (done.size() == 128)
                done.erase(done.begin());
            done.push_back(std::move(current));
            undone.clear();
        }
        current = {};
    }
    void move(bool redo) {
        commit();
        auto &from = redo ? undone : done;
        auto &to = redo ? done : undone;
        if (from.empty())
            return;
        ScopedValueSetter<bool> guard(restoring, true);
        auto &entry = from.back();
        if (entry.map)
            s.mapping.restore(redo ? entry.newMap : entry.oldMap);
        for (auto &d : entry.edits) {
            auto &slot = s.mapping.slots[d.id];
            slot.pending = -1;
            auto *param = slot.parameter;
            param->beginChangeGesture();
            param->setValueNotifyingHost(param->convertTo0to1(redo ? d.after : d.before));
            param->endChangeGesture();
        }
        if (entry.sound) {
            auto &sound = redo ? entry.newSound : entry.oldSound;
            s.identify(sound.index, sound.name, sound.category);
            s.resetNotes = true;
        }
        to.push_back(std::move(entry));
        from.pop_back();
    }
};
