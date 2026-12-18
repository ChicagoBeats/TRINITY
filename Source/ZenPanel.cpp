#include "ZenPanel.h"
using namespace juce;

static const Colour themeAccent[5] = { Colour(0xff8a4bff), Colour(0xff2ac8ff), Colour(0xffffa31a), Colour(0xffff3d7a), Colour(0xff2de07a) };

// ------------------------------------------------------------------ look and feel
void ZenLookAndFeel::applyMode()
{
    setAccent(accent);
    const Colour txt = dark ? Colour(0xffe6e9ef) : Colour(0xff30343b);
    setColour(Label::textColourId, txt);
    setColour(TextButton::textColourOffId, txt);
    setColour(TextButton::textColourOnId, dark ? Colours::white : Colour(0xff0f2f80));
    setColour(ComboBox::backgroundColourId, dark ? Colour(0xff23262c) : Colour(0xffe9ebef));
    setColour(ComboBox::textColourId, txt); setColour(ComboBox::arrowColourId, txt);
    setColour(ComboBox::outlineColourId, txt.withAlpha(0.35f));
    setColour(Slider::textBoxTextColourId, txt);
}

void ZenLookAndFeel::drawLinearSlider(Graphics& g, int x, int y, int w, int h, float pos, float, float, const Slider::SliderStyle, Slider& s)
{
    Rectangle<float> b((float) x, (float) y, (float) w, (float) h);
    if (s.getName() == "wheel")
    {
        auto r = b.reduced(2.f);
        ColourGradient body(Colour(0xff3c3f45), r.getX(), 0, Colour(0xff3c3f45), r.getRight(), 0, false);
        body.addColour(0.5, Colour(0xffa4a8b0)); g.setGradientFill(body); g.fillRoundedRectangle(r, 14.f);
        const float off = std::fmod(pos, 18.f);
        for (float yy = r.getY() + off - 18.f; yy < r.getBottom(); yy += 18.f)
            if (yy > r.getY() + 6.f && yy < r.getBottom() - 8.f)
            { g.setColour(Colour(0x66000000)); g.drawHorizontalLine((int) yy, r.getX() + 5, r.getRight() - 5);
              g.setColour(Colour(0x33ffffff)); g.drawHorizontalLine((int) yy + 2, r.getX() + 5, r.getRight() - 5); }
        g.setColour(Colour(0xaa000000)); g.drawRoundedRectangle(r, 14.f, 2.f);
        return;
    }
    const float cx = b.getCentreX();
    g.setColour(Colour(dark ? 0x77000000 : 0x55000000)); g.fillRoundedRectangle(cx - 4.f, b.getY() + 6.f, 8.f, b.getHeight() - 12.f, 4.f);
    g.setColour(accent.withAlpha(0.5f)); g.fillRoundedRectangle(cx - 2.5f, pos, 5.f, juce::jmax(0.f, b.getBottom() - 6.f - pos), 2.5f);
    const bool hot = s.isMouseOverOrDragging();
    const float glow = 0.25f + 0.2f * std::sin(time * 2.f + (float) x * 0.01f) + (hot ? 0.35f : 0.f);
    Rectangle<float> t(cx - 20.f, pos - 12.f, 40.f, 24.f);
    g.setColour(accent.withAlpha(glow * 0.6f)); g.fillRoundedRectangle(t.expanded(6.f), 12.f);
    g.setGradientFill(ColourGradient(Colours::white, t.getX(), t.getY(), Colour(0xffc0c4cb), t.getX(), t.getBottom(), false));
    g.fillRoundedRectangle(t, 7.f);
    g.setColour(Colour(0x66000000)); g.drawRoundedRectangle(t, 7.f, 1.5f);
    g.setColour(accent.withAlpha(0.85f)); g.fillRoundedRectangle(t.getX() + 6.f, t.getCentreY() - 1.5f, t.getWidth() - 12.f, 3.f, 1.5f);
}

void ZenLookAndFeel::drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider&)
{
    auto b = Rectangle<float>((float) x, (float) y, (float) w, (float) h).reduced(5.f);
    const float r = jmin(b.getWidth(), b.getHeight()) * 0.5f; auto c = b.getCentre(); const float ang = a0 + pos * (a1 - a0);
    Path track; track.addCentredArc(c.x, c.y, r, r, 0.f, a0, a1, true);
    g.setColour(Colour(0x44000000)); g.strokePath(track, PathStrokeType(5.f));
    Path val; val.addCentredArc(c.x, c.y, r, r, 0.f, a0, ang, true);
    g.setColour(accent.withAlpha(0.9f)); g.strokePath(val, PathStrokeType(5.f, PathStrokeType::curved, PathStrokeType::rounded));
    const float kr = r * 0.72f;
    g.setGradientFill(ColourGradient(Colour(0xfff6f7f9), c.x - kr * 0.4f, c.y - kr * 0.6f, Colour(0xff8c9098), c.x + kr * 0.6f, c.y + kr, true));
    g.fillEllipse(c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setColour(Colour(0x77000000)); g.drawEllipse(c.x - kr, c.y - kr, kr * 2, kr * 2, 1.6f);
    Path ind; ind.addRoundedRectangle(-2.5f, -kr + 3.f, 5.f, kr * 0.5f, 2.f);
    g.setColour(Colour(0xff2b2e34)); g.fillPath(ind, AffineTransform::rotation(ang).translated(c.x, c.y));
}

void ZenLookAndFeel::drawButtonBackground(Graphics& g, Button& b, const Colour&, bool, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced(2.f); const bool on = b.getToggleState();
    if (on) { g.setColour(accent.withAlpha(0.28f + 0.1f * std::sin(time * 2.f))); g.fillRoundedRectangle(r.expanded(3.f), 10.f); }
    g.setGradientFill(ColourGradient(dark ? Colour(0xff3c4048) : Colour(0xfff6f7f9), 0, r.getY(), dark ? Colour(0xff22252b) : Colour(0xffc2c5cc), 0, r.getBottom(), false));
    g.fillRoundedRectangle(r, 8.f);
    if (down) { g.setColour(Colour(0x22000000)); g.fillRoundedRectangle(r, 8.f); }
    g.setColour(on ? accent : Colour(0x55000000)); g.drawRoundedRectangle(r, 8.f, on ? 2.5f : 1.3f);
}

// ------------------------------------------------------------------ sidechain curve editor
class ScEditor : public Component
{
public:
    explicit ScEditor(TrinityProcessor& p) : proc(p)
    {
        auto addC = [&](ComboBox& c, std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment>& a, const char* id)
        {
            c.addItemList(dynamic_cast<AudioParameterChoice*>(p.apvts.getParameter(id))->choices, 1);
            addAndMakeVisible(c); a = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, id, c);
        };
        addC(modeBox, modeAtt, "scMode"); addC(rateBox, rateAtt, "duckRate");
        depth.setSliderStyle(Slider::RotaryHorizontalVerticalDrag); depth.setTextBoxStyle(Slider::TextBoxBelow, false, 140, 34);
        depth.setRotaryParameters(MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
        depth.setPopupDisplayEnabled(true, true, this);
        addAndMakeVisible(depth); depthAtt = std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.apvts, "duckDepth", depth);
        const char* nm[3] = { "MODE", "RATE", "DEPTH" };
        for (int i = 0; i < 3; ++i) { lbl[i].setText(nm[i], dontSendNotification); lbl[i].setJustificationType(Justification::centred); addAndMakeVisible(lbl[i]); }
        const char* sh[4] = { "Pump", "Gate", "Swell", "Flat" };
        for (int i = 0; i < 4; ++i)
        {
            shapes[i].setButtonText(sh[i]); addAndMakeVisible(shapes[i]);
            shapes[i].onClick = [this, i]
            {
                for (int k = 0; k < 32; ++k)
                {
                    const float x = ((float) k + 0.5f) / 32.f;
                    proc.setScPoint(k, i == 0 ? std::pow(1.f - x, 3.f) : i == 1 ? (x < 0.5f ? 1.f : 0.f) : i == 2 ? x : 0.f);
                }
            };
        }
        closeBtn.setButtonText("Close"); closeBtn.onClick = [this] { setVisible(false); }; addAndMakeVisible(closeBtn);
    }

    void resized() override
    {
        const int w = getWidth();
        for (int i = 0; i < 4; ++i) shapes[i].setBounds(300 + i * 125, 10, 115, 44);
        closeBtn.setBounds(w - 110, 10, 96, 44);
        lbl[0].setBounds(30, 372, 260, 28); modeBox.setBounds(30, 404, 260, 56);
        lbl[1].setBounds(310, 372, 200, 28); rateBox.setBounds(310, 404, 200, 56);
        lbl[2].setBounds(540, 372, 140, 28); depth.setBounds(540, 396, 140, 126);
    }

    void paint(Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        auto* l = dynamic_cast<TrinityLookAndFeel*>(&getLookAndFeel()); const Colour acc = l ? l->accent : Colours::white;
        g.setColour(Colour(0xf2101216)); g.fillRoundedRectangle(b, 18.f);
        g.setColour(acc.withAlpha(0.7f)); g.drawRoundedRectangle(b.reduced(1.f), 18.f, 3.f);
        g.setColour(Colours::white); g.setFont(Font(30.f, Font::bold)); g.drawText("SIDECHAIN CURVE", 24, 12, 280, 40, Justification::centredLeft);
        auto a = area();
        g.setColour(Colour(0xff0a0b0e)); g.fillRoundedRectangle(a, 8.f);
        g.setColour(Colours::white.withAlpha(0.08f));
        for (int i = 1; i < 4; ++i) g.drawHorizontalLine((int) (a.getY() + a.getHeight() * i / 4.f), a.getX(), a.getRight());
        for (int i = 1; i < 8; ++i) g.drawVerticalLine((int) (a.getX() + a.getWidth() * i / 8.f), a.getY(), a.getBottom());
        const float bw = a.getWidth() / 32.f; Path line;
        for (int i = 0; i < 32; ++i)
        {
            const float v = proc.getScPoint(i), top = a.getBottom() - v * a.getHeight();
            g.setColour(acc.withAlpha(0.45f)); g.fillRect(a.getX() + i * bw + 1.f, top, bw - 2.f, a.getBottom() - top);
            const float cx = a.getX() + (i + 0.5f) * bw; if (i == 0) line.startNewSubPath(cx, top); else line.lineTo(cx, top);
        }
        g.setColour(Colours::white); g.strokePath(line, PathStrokeType(3.f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour(Colours::white.withAlpha(0.55f)); g.setFont(Font(22.f));
        g.drawText("duck amount (top = full duck)  -  draw with the mouse", a.toNearestInt().removeFromBottom(30).reduced(10, 0), Justification::centredLeft);
    }

    void mouseDown(const MouseEvent& e) override { lastBin = -1; apply(e.position); }
    void mouseDrag(const MouseEvent& e) override { apply(e.position); }

private:
    Rectangle<float> area() const { return Rectangle<float>(30.f, 70.f, (float) getWidth() - 60.f, 290.f); }
    void apply(Point<float> p)
    {
        auto a = area(); if (!a.expanded(20.f).contains(p)) return;
        const int bin = jlimit(0, 31, (int) ((p.x - a.getX()) / a.getWidth() * 32.f));
        const float v = jlimit(0.f, 1.f, 1.f - (p.y - a.getY()) / a.getHeight());
        if (lastBin >= 0 && lastBin != bin)
            for (int k = jmin(lastBin, bin); k <= jmax(lastBin, bin); ++k)
            { const float t = (float) (k - lastBin) / (float) (bin - lastBin); proc.setScPoint(k, lastVal + (v - lastVal) * t); }
        proc.setScPoint(bin, v); lastBin = bin; lastVal = v;
    }

    TrinityProcessor& proc;
    ComboBox modeBox, rateBox; Slider depth; Label lbl[3]; TextButton shapes[4], closeBtn;
    std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> modeAtt, rateAtt;
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> depthAtt;
    int lastBin = -1; float lastVal = 0.f;
};

// ------------------------------------------------------------------ sphere
static void drawSphere(Graphics& g, Point<float> c, float r, double t, float level, int theme)
{
    static const uint32 pal[5][3] = { { 0xff4a18d8, 0xffb04bff, 0xff8a4bff }, { 0xff0a6bd8, 0xff3dfff2, 0xff2ac8ff }, { 0xffd06a00, 0xffffd36a, 0xffffa31a },
                                      { 0xffd01850, 0xffff9ab8, 0xffff3d7a }, { 0xff0f9a4a, 0xff9cffc4, 0xff2de07a } };
    const Colour core(pal[theme][0]), mid(pal[theme][1]), glow(pal[theme][2]);
    const float tt = (float) t, lv = jlimit(0.f, 1.f, level);
    g.setGradientFill(ColourGradient(glow.withAlpha(0.30f + 0.25f * lv), c.x, c.y, Colours::transparentBlack, c.x + r * 2.8f, c.y, true));
    g.fillEllipse(c.x - r * 2.8f, c.y - r * 2.8f, r * 5.6f, r * 5.6f);
    g.setColour(Colour(0xff15161a)); g.fillEllipse(c.x - r * 1.1f, c.y - r * 1.1f, r * 2.2f, r * 2.2f);
    g.setGradientFill(ColourGradient(Colour(0xffeceef2), c.x - r, c.y - r, Colour(0xff626670), c.x + r, c.y + r, false));
    g.drawEllipse(c.x - r * 1.1f, c.y - r * 1.1f, r * 2.2f, r * 2.2f, 7.f);
    g.setGradientFill(ColourGradient(core.darker(0.6f), c.x, c.y, Colour(0xff05030e), c.x + r, c.y + r * 0.2f, true));
    g.fillEllipse(c.x - r, c.y - r, r * 2.f, r * 2.f);

    g.saveState();
    Path clip; clip.addEllipse(c.x - r, c.y - r, r * 2.f, r * 2.f); g.reduceClipRegion(clip, AffineTransform());
    for (int i = 0; i < 18; ++i)   // swirling plasma strands
    {
        const float a = r * (0.25f + 0.7f * std::abs(std::sin((float) i * 1.37f + tt * 0.11f * (float) (1 + i % 3))));
        const float rot = tt * (0.25f + 0.04f * (float) i) * ((i % 2) ? 1.f : -1.f) + (float) i * 0.7f;
        Path p; const int N = 72;
        for (int k = 0; k <= N; ++k)
        {
            const float u = MathConstants<float>::twoPi * (float) k / (float) N;
            const float wob = 1.f + 0.06f * std::sin(u * 3.f + tt * 1.7f + (float) i) + 0.04f * std::sin(u * 5.f - tt * 2.3f);
            const float px = std::cos(u) * r * 0.95f * wob, py = std::sin(u) * a * wob;
            if (k == 0) p.startNewSubPath(px, py); else p.lineTo(px, py);
        }
        auto tr = AffineTransform::rotation(rot).translated(c.x, c.y);
        const float br = 0.5f + 0.5f * std::sin(tt * (0.7f + 0.1f * (float) i) + (float) i);
        g.setColour(mid.withAlpha(0.06f + 0.05f * lv)); g.strokePath(p, PathStrokeType(9.f), tr);
        g.setColour(((i % 3 == 0) ? Colours::white : mid).withAlpha(0.16f + 0.34f * br)); g.strokePath(p, PathStrokeType(2.2f), tr);
    }
    const float fx = c.x + std::sin(tt * 0.7f) * r * 0.15f, fy = c.y + std::cos(tt * 0.6f) * r * 0.12f;
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.32f + 0.3f * lv), fx, fy, Colours::transparentWhite, fx + r * 0.7f, fy, true));
    g.fillEllipse(fx - r * 0.7f, fy - r * 0.7f, r * 1.4f, r * 1.4f);
    g.restoreState();

    Path hl; hl.addCentredArc(c.x, c.y, r * 0.93f, r * 0.93f, 0.f, -2.5f, -1.0f, true);
    g.setColour(Colours::white.withAlpha(0.5f)); g.strokePath(hl, PathStrokeType(6.f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.35f), c.x - r * 0.45f, c.y - r * 0.55f, Colours::transparentWhite, c.x - r * 0.1f, c.y - r * 0.3f, true));
    g.fillEllipse(c.x - r * 0.7f, c.y - r * 0.8f, r * 0.6f, r * 0.45f);
    g.setColour(Colours::white.withAlpha(0.18f)); g.drawEllipse(c.x - r, c.y - r, r * 2.f, r * 2.f, 2.f);
}

// ------------------------------------------------------------------ panel
Rectangle<int> ZenPanel::R(float x, float y, float w, float h)
{ return { roundToInt(x * 1.7857f), roundToInt(y * 1.6064f), roundToInt(w * 1.7857f), roundToInt(h * 1.6064f) }; }

void ZenPanel::addFader(const String& id, const String& label, float x, float y, float w, float h)
{
    auto f = std::make_unique<Fader>(); auto r = R(x, y, w, h);
    f->s.setSliderStyle(Slider::LinearVertical); f->s.setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
    f->s.setPopupDisplayEnabled(true, true, this); f->s.setBounds(r);
    if (auto* rp = dynamic_cast<RangedAudioParameter*>(proc.apvts.getParameter(id)))
        f->s.setDoubleClickReturnValue(true, rp->convertFrom0to1(rp->getDefaultValue()));
    f->l.setText(label, dontSendNotification); f->l.setJustificationType(Justification::centred);
    f->l.setBounds(r.getX() - 22, r.getY() - 36, r.getWidth() + 44, 30);
    addAndMakeVisible(f->s); addAndMakeVisible(f->l);
    f->a = std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, id, f->s);
    faders.push_back(std::move(f));
}

void ZenPanel::addKnob(const String& id, const String& label, float x, float y)
{
    auto k = std::make_unique<Knob>(); const int kx = roundToInt(x * 1.7857f), ky = roundToInt(y * 1.6064f);
    k->s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag); k->s.setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
    k->s.setRotaryParameters(MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
    k->s.setPopupDisplayEnabled(true, true, this); k->s.setBounds(kx, ky, 78, 78);
    if (auto* rp = dynamic_cast<RangedAudioParameter*>(proc.apvts.getParameter(id)))
        k->s.setDoubleClickReturnValue(true, rp->convertFrom0to1(rp->getDefaultValue()));
    k->l.setText(label, dontSendNotification); k->l.setJustificationType(Justification::centred); k->l.setBounds(kx - 14, ky - 30, 106, 28);
    addAndMakeVisible(k->s); addAndMakeVisible(k->l);
    k->a = std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, id, k->s);
    knobs.push_back(std::move(k));
}

TextButton& ZenPanel::addTog(const String& id, const String& text, float x, float y, float w, float h)
{
    auto t = std::make_unique<Tog>(); t->b.setButtonText(text); t->b.setClickingTogglesState(true); t->b.setBounds(R(x, y, w, h));
    addAndMakeVisible(t->b);
    t->a = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, id, t->b);
    auto& ref = t->b; togs.push_back(std::move(t)); return ref;
}

void ZenPanel::addCombo(const String& id, const String& label, float x, float y, float w, float h)
{
    auto c = std::make_unique<Combo>(); auto r = R(x, y, w, h);
    c->c.addItemList(dynamic_cast<AudioParameterChoice*>(proc.apvts.getParameter(id))->choices, 1); c->c.setBounds(r);
    c->l.setText(label, dontSendNotification); c->l.setJustificationType(Justification::centred); c->l.setBounds(r.getX(), r.getY() - 32, r.getWidth(), 28);
    addAndMakeVisible(c->c); addAndMakeVisible(c->l);
    c->a = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, id, c->c);
    combos.push_back(std::move(c));
}

void ZenPanel::setupButton(TextButton& b, const String& text, float x, float y, float w, float h)
{ b.setButtonText(text); b.setBounds(R(x, y, w, h)); addAndMakeVisible(b); }

ZenPanel::ZenPanel(TrinityProcessor& p)
    : proc(p), keyboard(p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
{
    setSize(2400, 1200); setLookAndFeel(&zlnf);

    // Saturation / HPF / Limiter / VCF
    addTog("satOn", "On/Off", 48, 53, 46, 24);
    addKnob("satWet", "Wet", 50, 125); addKnob("satAmt", "Sat", 50, 190);
    addFader("satPre", "Pre", 114, 110, 24, 135); addFader("satPost", "Post", 156, 110, 24, 135);
    addFader("outHpf", "Freq", 233, 110, 24, 135);
    addFader("limLevel", "Level", 308, 110, 24, 135);
    addFader("cutoff", "Freq", 381, 110, 24, 135); addFader("reso", "Q", 426, 110, 24, 135); addFader("vcfGain", "Gain", 470, 110, 24, 135);
    addCombo("fType", "Type", 512, 125, 88, 28);

    // Envelopes
    addFader("aAtk", "A", 63, 345, 24, 140); addFader("aDec", "D", 108, 345, 24, 140); addFader("aSus", "S", 150, 345, 24, 140); addFader("aRel", "R", 195, 345, 24, 140);
    addTog("fEnvOn", "On/Off", 470, 268, 46, 24);
    addFader("fAtk", "A", 268, 345, 24, 140); addFader("fDec", "D", 313, 345, 24, 140); addFader("fSus", "S", 357, 345, 24, 140); addFader("fRel", "R", 402, 345, 24, 140);
    addFader("fEnvLevel", "Lvl", 443, 345, 24, 140); addFader("fEnvAmt", "Int", 487, 345, 24, 140);

    // Reverb & chorus
    addTog("rcOn", "On/Off", 758, 53, 46, 24);
    addKnob("reverbMix", "Wet", 808, 74);
    addCombo("chorusMode", "Chorus mode", 758, 160, 92, 28);
    addFader("reverbSize", "Size", 863, 125, 24, 115); addFader("revWidth", "Width", 907, 125, 24, 115); addFader("revDamp", "Damp", 951, 125, 24, 115);
    addKnob("chorusDepth", "Depth", 868, 270); addKnob("chorusRate", "Rate", 927, 270);
    addFader("chorusMix", "Chorus", 863, 365, 24, 115); addFader("fxHpf", "HPF", 907, 365, 24, 115); addFader("fxLpf", "LPF", 951, 365, 24, 115);

    // Delay
    addTog("dlOn", "On/Off", 1018, 53, 46, 24);
    addKnob("delayMix", "Wet", 1020, 125); addKnob("delaySpread", "Spread", 1020, 190);
    addFader("delayTime", "L", 1077, 110, 24, 135); addFader("delayTimeR", "R", 1122, 110, 24, 135);
    addFader("delayFb", "L", 1168, 110, 24, 135); addFader("delayFbR", "R", 1212, 110, 24, 135);
    addFader("dlHpf", "HPF", 1256, 110, 24, 135); addFader("dlLpf", "LPF", 1298, 110, 24, 135);

    // Arpeggiator
    addTog("arpOn", "On/Off", 1018, 278, 46, 24); addTog("arpHold", "Hold", 1075, 278, 46, 24);
    addFader("arpOct", "Oct", 1030, 345, 24, 125);
    addCombo("arpTime", "Time", 1085, 345, 92, 28); addCombo("arpPattern", "Pattern", 1190, 345, 120, 28);

    // Row below the panels, wheels, performance faders
    addTog("scLock", "Sidechain lock", 35, 507, 82, 24);
    setupButton(scCurveBtn, "Sidechain curve", 127, 507, 104, 24);
    addTog("mono", "Mono legato", 338, 507, 72, 24);
    setupButton(velBtn, "Velocity curve", 1232, 507, 98, 24);
    addFader("vintage", "Vintage", 190, 590, 24, 110); addFader("samplerPitch", "Pitch", 235, 590, 24, 110); addFader("glide", "Glide", 290, 590, 24, 110);

    for (auto* w : { &pitchWheel, &modWheel })
    {
        w->setSliderStyle(Slider::LinearVertical); w->setTextBoxStyle(Slider::NoTextBox, false, 0, 0); w->setName("wheel"); addAndMakeVisible(w);
    }
    pitchWheel.setRange(-1.0, 1.0); pitchWheel.setValue(0.0, dontSendNotification); pitchWheel.setBounds(R(40, 570, 50, 128));
    modWheel.setRange(0.0, 1.0); modWheel.setValue(0.0, dontSendNotification); modWheel.setBounds(R(110, 570, 50, 128));
    pitchWheel.onValueChange = [this] { sendWheel(true, (float) pitchWheel.getValue()); };
    pitchWheel.onDragEnd = [this] { pitchWheel.setValue(0.0, sendNotificationSync); };
    modWheel.onValueChange = [this] { sendWheel(false, (float) modWheel.getValue()); };
    for (auto* l : { &pitchLbl, &modLbl }) { l->setJustificationType(Justification::centred); addAndMakeVisible(l); }
    pitchLbl.setText("Pitch", dontSendNotification); modLbl.setText("Mod", dontSendNotification);
    pitchLbl.setBounds(R(30, 545, 70, 20)); modLbl.setBounds(R(100, 545, 70, 20));

    // Centre column
    presetLabel.setJustificationType(Justification::centred); presetLabel.getProperties().set("big", true);
    presetLabel.setBounds(R(540, 432, 190, 30)); addAndMakeVisible(presetLabel);
    setupButton(aboutBtn, "About", 536, 470, 44, 26); setupButton(loadBtn, "Load", 584, 470, 44, 26);
    setupButton(zoomBtn, "Zoom", 632, 470, 44, 26); setupButton(sphereBtn, "Sphere", 680, 470, 52, 26);
    setupButton(undoBtn, "Undo", 540, 503, 40, 24); setupButton(redoBtn, "Redo", 584, 503, 40, 24);
    setupButton(modeBtn, "Dark", 628, 503, 50, 24); setupButton(backBtn, "MAIN", 682, 503, 50, 24);

    keyboard.setAvailableRange(36, 96); keyboard.setKeyWidth(49.f); keyboard.setScrollButtonsVisible(false);
    keyboard.setBounds(R(335, 540, 995, 165)); addAndMakeVisible(keyboard);

    scEditor = std::make_unique<ScEditor>(p); scEditor->setBounds(R(250, 95, 520, 330)); addChildComponent(*scEditor);

    backBtn.onClick = [this] { if (onBack) onBack(); };
    zoomBtn.onClick = [this] { if (onZoom) onZoom(); };
    loadBtn.onClick = [this] { showPresetMenu(); };
    velBtn.onClick = [this] { showVelocityMenu(); };
    scCurveBtn.onClick = [this] { scEditor->setVisible(!scEditor->isVisible()); if (scEditor->isVisible()) scEditor->toFront(false); };
    undoBtn.onClick = [this] { proc.undoManager.undo(); };
    redoBtn.onClick = [this] { proc.undoManager.redo(); };
    sphereBtn.onClick = [this] { theme = (theme + 1) % 5; applyTheme(); };
    modeBtn.onClick = [this] { dark = !dark; modeBtn.setButtonText(dark ? "Light" : "Dark"); applyTheme(); };
    aboutBtn.onClick = [] { NativeMessageBox::showMessageBoxAsync(AlertWindow::InfoIcon, "ZEN",
        "ZEN is Trinity's deep sound-design overlay: saturation, filter, envelopes, reverb/chorus, stereo delay, arpeggiator, drawable sidechain curve, mono legato, glide and vintage drift."); };

    applyTheme(); refreshLabels();
}

ZenPanel::~ZenPanel() { setLookAndFeel(nullptr); }

void ZenPanel::applyTheme() { zlnf.setTheme(themeAccent[theme], dark); sendLookAndFeelChange(); }

void ZenPanel::sendWheel(bool pitch, float v)
{
    auto m = pitch ? MidiMessage::pitchWheel(1, jlimit(0, 16383, 8192 + (int) (v * 8191.f))) : MidiMessage::controllerEvent(1, 1, jlimit(0, 127, (int) (v * 127.f)));
    m.setTimeStamp(Time::getMillisecondCounterHiRes() * 0.001);
    proc.collector.addMessageToQueue(m);
}

void ZenPanel::updatePopupScale() { zlnf.popupFont = 22.f / jmax(0.1f, Component::getApproximateScaleFactorForComponent(this)); }

void ZenPanel::refreshLabels()
{
    presetLabel.setText(proc.univActive ? String(Universe::sources()[(size_t) proc.univSource].name).toUpperCase()
                        : proc.currentPreset >= 0 ? proc.presets[(size_t) proc.currentPreset].name.toUpperCase() : String("INIT"), dontSendNotification);
}

void ZenPanel::showPresetMenu()
{
    updatePopupScale();
    PopupMenu m; std::map<String, std::map<String, PopupMenu>> groups;
    for (size_t i = 0; i < proc.presets.size(); ++i)
    {
        auto& p = proc.presets[i];
        groups[p.category.upToFirstOccurrenceOf(": ", false, false)][p.category.fromFirstOccurrenceOf(": ", false, false)]
            .addItem(1000 + (int) i, p.name, true, (int) i == proc.currentPreset);
    }
    for (auto& g : groups) { PopupMenu sub; for (auto& c : g.second) sub.addSubMenu(c.first, c.second); m.addSubMenu(g.first, sub); }
    Component::SafePointer<ZenPanel> sp(this);
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(&loadBtn), [sp](int r)
    { if (sp != nullptr && r >= 1000) { sp->proc.applyPreset(r - 1000); sp->refreshLabels(); } });
}

void ZenPanel::showVelocityMenu()
{
    updatePopupScale();
    PopupMenu m; const char* names[5] = { "Linear", "Soft", "Hard", "Compressed", "Fixed" }; const int cur = (int) proc.pc.velCurve->load();
    for (int i = 0; i < 5; ++i) m.addItem(i + 1, names[i], true, i == cur);
    Component::SafePointer<ZenPanel> sp(this);
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(&velBtn), [sp](int r)
    {
        if (sp == nullptr || r <= 0) return;
        if (auto* prm = sp->proc.apvts.getParameter("velCurve")) { prm->beginChangeGesture(); prm->setValueNotifyingHost(prm->convertTo0to1((float) (r - 1))); prm->endChangeGesture(); }
    });
}

void ZenPanel::tick(double t)
{
    time = t; zlnf.time = (float) t;
    level += (proc.getOutLevel() - level) * 0.25f;
    refreshLabels();
    repaint();
}

void ZenPanel::paint(Graphics& g)
{
    auto b = getLocalBounds().toFloat(); const Colour acc = themeAccent[theme];
    g.setGradientFill(ColourGradient(dark ? Colour(0xff2b2e35) : Colour(0xffdadce1), 0, 0, dark ? Colour(0xff0b0c0f) : Colour(0xff6f737c), b.getWidth(), b.getHeight(), false));
    g.fillRect(b);
    {   // slow light sweep over the metal
        const float pos = (float) std::fmod(time * 0.05, 1.8) - 0.4f, cx = pos * b.getWidth();
        ColourGradient sw(Colours::transparentWhite, cx - 300.f, 0, Colours::transparentWhite, cx + 300.f, b.getHeight() * 0.3f, false);
        sw.addColour(0.5, Colours::white.withAlpha(dark ? 0.05f : 0.12f)); g.setGradientFill(sw); g.fillRect(b);
    }
    const Point<float> sc(1136.f, 410.f); const float sr = 175.f;
    g.setGradientFill(ColourGradient(acc.withAlpha(0.20f + 0.2f * level), sc.x, sc.y, Colours::transparentBlack, sc.x + 1000.f, sc.y, true));
    g.fillRect(b);   // sphere light spilling over the panel

    const Colour edge = Colour(dark ? 0x40ffffff : 0x55000000), txt = dark ? Colour(0xffe6e9ef) : Colour(0xff30343b);
    auto box = [&](float x, float y, float w, float h, const char* title)
    {
        auto r = R(x, y, w, h).toFloat();
        g.setColour(Colour(dark ? 0x40000000 : 0x14000000)); g.fillRoundedRectangle(r, 12.f);
        g.setColour(edge); g.drawRoundedRectangle(r, 12.f, 1.5f);
        if (title) { g.setColour(Colour(0xffe9632b)); g.fillRect(r.getX() + 8.f, r.getY() + 12.f, 4.f, 22.f);
                     g.setColour(txt); g.setFont(Font(25.f, Font::bold)); g.drawText(title, (int) r.getX() + 20, (int) r.getY() + 8, (int) r.getWidth() - 100, 30, Justification::centredLeft); }
    };
    box(33, 45, 174, 212, "Saturation"); box(207, 45, 75, 212, "HPF"); box(282, 45, 74, 212, "Lim"); box(356, 45, 258 - 80, 212, "VCF");
    box(33, 262, 207, 233, "Amp ADSR"); box(240, 262, 290, 233, "VCF ADSR");
    box(742, 45, 261, 450, "Reverb & Chorus"); box(1003, 45, 327, 212, "Delay"); box(1003, 262, 327, 233, "Arpeggiator");
    g.setColour(txt.withAlpha(0.7f)); g.setFont(Font(21.f));
    auto cap = [&](const char* s, float x, float y, float w) { auto r = R(x, y, w, 12); g.drawText(s, r, Justification::centred); };
    cap("Time", 1077, 246, 70); cap("Feedback", 1168, 246, 90);

    // arch + sphere + title
    {
        auto arch = R(530, 45, 212, 450).toFloat(); Path ap; ap.addRoundedRectangle(arch.getX(), arch.getY(), arch.getWidth(), arch.getHeight(), 60.f);
        g.setColour(Colour(dark ? 0x22000000 : 0x10000000)); g.fillPath(ap); g.setColour(edge); g.strokePath(ap, PathStrokeType(1.5f));
    }
    g.setColour(txt); g.setFont(Font("Segoe UI", 54.f, Font::bold)); g.drawText("ZEN", Rectangle<int>(1010, 66, 250, 70), Justification::centred);
    drawSphere(g, sc, sr, time, level, theme);
    g.setColour(Colour(0xdd0d0e12)); g.fillRoundedRectangle(R(540, 432, 190, 30).toFloat(), 8.f);
}
