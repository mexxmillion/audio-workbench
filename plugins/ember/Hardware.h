// Lettering is sized by role. Keep readouts aligned as the value changes.
static Font silk(float height, float spacing = .05f) {
    return Font(FontOptions("Helvetica Neue", "Regular", height)).withExtraKerningFactor(spacing);
}
static Font panelHeading() {
    return Font(FontOptions("Helvetica Neue", "Medium", 11.2f)).withExtraKerningFactor(.095f);
}
static Font dialCaption() {
    return silk(10.35f, .06f);
}
static Font digits(float height) {
    return Font(FontOptions("Menlo", height, Font::plain));
}
// Hardware families are assigned per control at layout time.
struct Hardware : LookAndFeel_V4 {
    int family;
    explicit Hardware(int model) : family(model) {}
    Font getComboBoxFont(ComboBox &b) override {
        return b.getProperties().contains("patch") ? digits(15) : silk(11.5f, .025f);
    }
    Label *createSliderTextBox(Slider &s) override {
        auto *label = LookAndFeel_V4::createSliderTextBox(s);
        label->setFont(digits(s.getProperties().contains("master") ? 11.4f : 12.1f));
        label->setBorderSize(BorderSize<int>(0));
        return label;
    }
    void drawComboBox(Graphics &g, int w, int h, bool down, int, int, int, int, ComboBox &box) override {
        if (box.getProperties().contains("patch")) {
            g.setColour(phosphor);
            Path arrow;
            arrow.addTriangle(w - 15, 12, w - 7, 12, w - 11, 17);
            g.fillPath(arrow);
            return;
        }
        auto r = box.getLocalBounds().toFloat().reduced(1);
        g.setColour(Colour(0xff080809));
        g.fillRoundedRectangle(r, 3);
        g.setColour(Colour(0xff706a61));
        g.drawHorizontalLine(h - 1, 2, w - 2);
        r = r.reduced(1);
        g.setGradientFill(ColourGradient(Colour(0xff101012), 0, 2, Colour(0xff1a1919), 0, h, false));
        g.fillRoundedRectangle(r, 2);
        Path arrow;
        arrow.addTriangle(w - 16, h * .44f, w - 9, h * .44f, w - 12.5f, h * .59f);
        g.setColour(down ? cream : copper);
        g.fillPath(arrow);
    }
    void drawRotarySlider(Graphics &g, int x, int y, int w, int h, float pos, float start, float end,
                          Slider &s) override {
        float cx = x + w * .5f, cy = y + h * .5f, R = std::min(w, h) * .465f, angle = start + (end - start) * pos;
        const bool big = R > 44, prophet = family == 2, metal = family == 0 || family == 4;
        auto colour = copper;
        auto mark = [&](float a, float from, float to, float width) {
            float u = std::sin(a), v = -std::cos(a);
            g.drawLine(cx + u * from, cy + v * from, cx + u * to, cy + v * to, width);
        };
        auto dot = [&](float a, float dist, float size, Colour c) {
            g.setColour(c);
            g.fillEllipse(cx + dist * std::sin(a) - size, cy - dist * std::cos(a) - size, 2 * size, 2 * size);
        };
        auto disc = [&](float radius, float dy, Colour c) {
            g.setColour(c);
            g.fillEllipse(cx - radius, cy - radius + dy, 2 * radius, 2 * radius);
        };
        auto bevel = [&](float radius, float dy, unsigned top, unsigned bottom) {
            g.setGradientFill(ColourGradient(Colour(top), cx - radius * .45f, cy - radius + dy, Colour(bottom),
                                             cx + radius * .3f, cy + radius + dy, false));
            g.fillEllipse(cx - radius, cy - radius + dy, 2 * radius, 2 * radius);
        };
        int n = big ? 20 : R < 21 ? 8 : 10;
        if (s.getProperties().contains("detents"))
            n = int(s.getMaximum());
        else if (s.getInterval() == 1 && s.getMaximum() - s.getMinimum() == 4)
            n = 4;
        for (int k = 0; k <= n; k++) {
            bool major = n <= 6 || k % (n == 20 ? 5 : n == 10 ? 5 : 2) == 0;
            float a = start + (end - start) * k / n;
            g.setColour(cream.withAlpha(major ? .91f : .68f));
            if (prophet && major)
                dot(a, .965f * R, big ? 1.9f : 1.15f, cream);
            else
                mark(a, R * (major ? .835f : .90f), R, major ? 1.85f : 1.12f);
        }
        if (s.getMinimum() < 0 && s.getMaximum() == -s.getMinimum())
            dot((start + end) / 2, R, 1.7f, colour);
        float r = R * .755f;
        for (int i = 5; i > 0; i--)
            disc(r + i * .85f, 2 + i * .6f, Colours::black.withAlpha(.14f));
        disc(r + 1.1f, 1.2f, Colour(0xff090808));
        bevel(r, 0, 0xff847e75, 0xff070608);
        bevel(r * .95f, 0, 0xff424145, 0xff0a0909);
        if (s.getProperties().contains("master")) {
            // Turned aluminium cap with a dark witness line.
            bevel(r, 0, 0xffefeee7, 0xff414344);
            bevel(r * .94f, 0, 0xff565859, 0xffdfddd4);
            ColourGradient face(Colour(0xfffaf8ef), cx - r, cy - r, Colour(0xff737679), cx + r, cy + r, false);
            face.addColour(.19, Colour(0xffe1e2df));
            face.addColour(.33, Colour(0xffa5a7a6));
            face.addColour(.44, Colour(0xffbdbeba));
            face.addColour(.56, Colour(0xffeeeae3));
            face.addColour(.69, Colour(0xffbabbb7));
            face.addColour(.85, Colour(0xff848785));
            g.setGradientFill(face);
            float cap = r * .87f;
            g.fillEllipse(cx - cap, cy - cap, 2 * cap, 2 * cap);
            g.setColour(Colours::black.withAlpha(.10f));
            for (float k = 2; k < cap; k += 1.3f)
                g.drawEllipse(cx - k, cy - k, 2 * k, 2 * k, .55f);
            g.setColour(Colour(0xff141719));
            mark(angle, r * .35f, r * .9f, 2.5f);
            return;
        }
        int ribs = metal ? 12 : prophet ? 30 : 44;
        for (int k = 0; k < ribs; k++) {
            float t = tau * k / ribs;
            if (metal) {
                dot(t, r * .89f, .108f * r, Colour(0xff09090a));
                dot(t, r * .86f, .084f * r, Colour(0xff1c1b1c));
            } else {
                g.setColour(Colours::black.withAlpha(.85f));
                mark(t, .78f * r, r, 1.3f);
                g.setColour(Colours::white.withAlpha(.16f));
                mark(t + .047f, .79f * r, r, .65f);
            }
        }
        bevel(.84f * r, 0, 0xff555353, 0xff0b0a0b);
        bevel(.795f * r, 0, 0xff353536, 0xff101011);
        {
            // Spun aluminium with two opposed highlights and a machined rim.
            disc(.62f * r, 0, Colour(0xff080809));
            bevel(.585f * r, 0, 0xfffcf9eb, 0xff777571);
            float cap = .535f * r;
            int segments = big ? 128 : 60;
            for (int i = 0; i < segments; i++) {
                float a = tau * i / segments, b = a + tau * 1.28f / segments;
                float light = .68f + .185f * std::cos(2 * a + .83f) + .092f * std::sin(4 * a);
                g.setColour(Colour::fromFloatRGBA(light, light * .985f, light * .94f, 1));
                Path p;
                p.addTriangle(cx, cy, cx + cap * sin(a), cy - cap * cos(a), cx + cap * sin(b), cy - cap * cos(b));
                g.fillPath(p);
            }
            g.setColour(Colours::black);
            mark(angle, r * .56f, r * 1.02f, big ? 6 : 3.7f);
            g.setColour(cream);
            mark(angle, r * .59f, r, big ? 4 : 2.4f);
        }
        if (s.isMouseOverOrDragging()) {
            g.setColour(colour);
            g.drawEllipse(cx - r, cy - r, r * 2, r * 2, 1.3f);
        }
    }
    int getSliderThumbRadius(Slider &s) override {
        return s.isVertical() ? 10 : LookAndFeel_V4::getSliderThumbRadius(s);
    }
    void drawLinearSlider(Graphics &g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle,
                          Slider &slider) override {
        float cx = x + w * .5f, span = std::min(29.f, w * .43f);
        bool juno = family == 1;
        for (int k = 0; k <= 10; k += (h < 60 ? 2 : 1)) {
            float len = k % 5 == 0 ? span : .77f * span;
            int yy = roundToInt(y + h * k * .1f);
            bool zero = k == 5 && slider.getMinimum() == -slider.getMaximum();
            g.setColour(zero ? copper : cream.withAlpha(k % 5 == 0 ? .85f : .44f));
            g.drawHorizontalLine(yy, cx - len, cx - 6);
            g.drawHorizontalLine(yy, cx + 6, cx + len);
        }
        g.setColour(Colour(0xff767374));
        g.fillRoundedRectangle(cx - 4, y - 4, 8, h + 9, 4);
        g.setColour(Colour(0xff08080a));
        g.fillRoundedRectangle(cx - 3.8f, y - 5, 7.6f, h + 9, 4);
        g.setColour(Colour(0xff222124));
        g.fillRect(cx + 1, y * 1.f, 1.2f, h * 1.f);
        float a = std::min(span - 1, juno ? 14.f : 19.f), b = juno ? 9 : 8;
        for (int i = 4; i >= 1; i--) {
            g.setColour(Colours::black.withAlpha(.22f));
            g.fillRoundedRectangle(cx - a - i, pos - b + i, 2 * a + 2 * i, 2 * b + 2 * i, 3);
        }
        g.setColour(Colours::black);
        g.fillRoundedRectangle(cx - a - 1, pos - b - 1, 2 * a + 2, 2 * b + 3, 2);
        ColourGradient surface(Colour(0xffaaa6a0), 0, pos - b, Colour(0xff181719), 0, pos + b, false);
        surface.addColour(.14, Colour(0xff47464a));
        surface.addColour(.5, Colour(0xff171719));
        surface.addColour(.86, Colour(0xff363538));
        g.setGradientFill(surface);
        g.fillRoundedRectangle(cx - a, pos - b, 2 * a, 2 * b, 1.6f);
        g.setColour(copper);
        g.fillRect(cx - a + 1, pos - 1.6f, 2 * a - 2, 3.2f);
    }
};
