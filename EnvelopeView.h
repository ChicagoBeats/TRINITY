#pragma once
#include <JuceHeader.h>

// Draggable ADSR display bound to four parameters.
class EnvelopeView : public juce::Component
{
public:
    EnvelopeView(juce::AudioProcessorValueTreeState& a, juce::String aId, juce::String dId, juce::String sId, juce::String rId)
        : apvts(a), ids { aId, dId, sId, rId } {}

    void setAccent(juce::Colour c) { accent = c; }

    void paint(juce::Graphics& g) override
    {
        auto b = area();
        g.setColour(juce::Colours::black.withAlpha(0.55f)); g.fillRoundedRectangle(getLocalBounds().toFloat(), 12.f);
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        for (int i = 1; i < 4; ++i) g.drawHorizontalLine((int) (b.getY() + b.getHeight() * i / 4.f), b.getX(), b.getRight());
        auto p = points();
        juce::Path path; path.startNewSubPath(p[0]);
        for (int i = 1; i < 5; ++i) path.lineTo(p[i]);
        juce::Path fill(path); fill.lineTo(p[4].x, b.getBottom()); fill.lineTo(p[0].x, b.getBottom()); fill.closeSubPath();
        g.setColour(accent.withAlpha(0.14f)); g.fillPath(fill);
        g.setColour(accent); g.strokePath(path, juce::PathStrokeType(4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        for (int i = 1; i < 5; ++i)
        {
            g.setColour(juce::Colours::white); g.fillEllipse(p[i].x - 9, p[i].y - 9, 18, 18);
            g.setColour(accent); g.drawEllipse(p[i].x - 9, p[i].y - 9, 18, 18, 2.5f);
        }
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        auto p = points(); handle = -1; float best = 40.f;
        for (int i = 1; i < 5; ++i) { auto d = p[i].getDistanceFrom(e.position); if (d < best) { best = d; handle = i; } }
        if (handle > 0) for (auto& id : ids) if (auto* q = apvts.getParameter(id)) q->beginChangeGesture();
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (handle < 0) return;
        auto b = area(); auto p = points();
        auto time = [&](float dx) { return juce::jlimit(0.001f, 5.f, 5.f * std::pow(juce::jmax(0.f, dx) / (b.getWidth() * span), 1.f / curve)); };
        if (handle == 1) set(ids[0], time(e.position.x - b.getX()));
        if (handle == 2) { set(ids[1], time(e.position.x - p[1].x)); set(ids[2], juce::jlimit(0.f, 1.f, 1.f - (e.position.y - b.getY()) / b.getHeight())); }
        if (handle == 3) set(ids[2], juce::jlimit(0.f, 1.f, 1.f - (e.position.y - b.getY()) / b.getHeight()));
        if (handle == 4) set(ids[3], time(e.position.x - p[3].x));
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        if (handle > 0) for (auto& id : ids) if (auto* q = apvts.getParameter(id)) q->endChangeGesture();
        handle = -1;
    }

private:
    juce::Rectangle<float> area() const { return getLocalBounds().toFloat().reduced(26.f); }
    float val(const juce::String& id) const { return apvts.getRawParameterValue(id)->load(); }
    void set(const juce::String& id, float v) { if (auto* q = apvts.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(v)); }

    std::array<juce::Point<float>, 5> points() const
    {
        auto b = area();
        auto seg = [&](float t) { return b.getWidth() * span * std::pow(t / 5.f, curve); };
        std::array<juce::Point<float>, 5> p;
        p[0] = { b.getX(), b.getBottom() };
        p[1] = { p[0].x + seg(val(ids[0])), b.getY() };
        p[2] = { p[1].x + seg(val(ids[1])), b.getY() + (1.f - val(ids[2])) * b.getHeight() };
        p[3] = { p[2].x + b.getWidth() * 0.18f, p[2].y };
        p[4] = { p[3].x + seg(val(ids[3])), b.getBottom() };
        return p;
    }

    juce::AudioProcessorValueTreeState& apvts;
    juce::String ids[4];
    juce::Colour accent { 0xffc9d3e6 };
    int handle = -1;
    static constexpr float span = 0.2f, curve = 0.35f;
};
