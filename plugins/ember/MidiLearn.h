#pragma once
// One absolute CC per target. Zero means unassigned. Audio publishes the latest
// value, while the message thread updates the host parameter and its attachments.
struct MidiLearn : private Timer {
    struct Slot {
        RangedAudioParameter *parameter = nullptr;
        std::atomic<int> key{0}, pending{-1};
        std::vector<int> order;
    };
    Slot slots[Count];
    std::atomic<int> armed{-1}, received{0};
    std::atomic<bool> dirty{false};
    static int code(int channel, int cc) { return 128 * channel + cc; }
    static bool allowed(int cc) {
        return cc > 0 && cc < 120 && cc != 1 && cc != 32 && cc != 64 && (cc < 96 || cc > 101);
    }
    static String caption(int key) { return "Ch " + String(key / 128) + "  CC " + String(key % 128); }
    void init(State &state) {
        for (int i = 0; i < Count; ++i) {
            auto &slot = slots[i];
            slot.parameter = state.getParameter(idFor(i));
            if (steppedDial(i) && i != Arp)
                slot.order = DivisionDial::makeOrder(i);
        }
        startTimerHz(60);
    }
    ~MidiLearn() override { stopTimer(); }
    void cancel() {
        armed = -1;
        received = 0;
    }
    void arm(int i) {
        cancel();
        armed = i;
    }
    void bind(int i, int key) {
        if (key)
            for (auto &slot : slots)
                if (slot.key == key) {
                    slot.key = 0;
                    slot.pending = -1;
                }
        slots[i].pending = -1;
        slots[i].key = key;
    }
    void clearPending() {
        for (auto &slot : slots)
            slot.pending = -1;
    }
    void controller(int channel, int cc, int value, Engine &engine) {
        if (!allowed(cc) || (cc == 74 && engine.isMember(channel)))
            return;
        int key = code(channel, cc);
        int i = armed.load();
        if (i >= 0) {
            int empty = 0;
            received.compare_exchange_strong(empty, (i + 1) * 4096 + key);
            return;
        }
        for (int j = 0; j < Count; ++j) {
            auto &slot = slots[j];
            if (slot.key.load() != key)
                continue;
            slot.pending = value;
            dirty = true;
            engine.target[j] = raw(slot, value);
            return;
        }
    }
    static float raw(const Slot &slot, int v) {
        if (!slot.order.empty())
            return float(slot.order[roundToInt((slot.order.size() - 1) * v / 127.0)]);
        return slot.parameter->convertFrom0to1(v / 127.f);
    }
    void timerCallback() override {
        if (!dirty.exchange(false))
            return;
        for (auto &slot : slots) {
            int v = slot.pending.load();
            if (v < 0)
                continue;
            if (slot.key.load())
                slot.parameter->setValueNotifyingHost(slot.parameter->convertTo0to1(raw(slot, v)));
            slot.pending.compare_exchange_strong(v, -1);
        }
    }
    String save() const {
        StringArray entries;
        for (int i = 0; i < Count; ++i)
            if (int key = slots[i].key.load())
                entries.add(String(i) + "=" + String(key));
        return entries.joinIntoString(",");
    }
    void restore(const String &data) {
        cancel();
        for (auto &slot : slots) {
            slot.key = 0;
            slot.pending = -1;
        }
        for (auto entry : StringArray::fromTokens(data, ",", "")) {
            auto a = entry.upToFirstOccurrenceOf("=", false, false);
            auto b = entry.fromFirstOccurrenceOf("=", false, false);
            int i = a.getIntValue(), key = b.getIntValue();
            if (a == String(i) && b == String(key) && isPositiveAndBelow(i, Count) && key >= 128 &&
                key < 17 * 128 && allowed(key % 128))
                bind(i, key);
        }
    }
};
