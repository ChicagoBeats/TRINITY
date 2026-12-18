#pragma once
#include <JuceHeader.h>

class TrinityLookAndFeel : public juce::LookAndFeel_V4
{
public:
    float time = 0.f;
    float popupFont = 22.f;   // menu text size in design units; the editor divides by the zoom so menus stay readable
    juce::Colour accent { 0xffc9d3e6 };

    TrinityLookAndFeel() { setAccent(accent); }

    void setAccent(juce::Colour c)
    {
        accent = c;
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff0d0f13));
        setColour(juce::ComboBox::textColourId, juce::Colours::white);
        setColour(juce::ComboBox::outlineColourId, c.withAlpha(0.6f));
        setColour(juce::ComboBox::arrowColourId, c);
        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff0d0f13));
        setColour(juce::PopupMenu::textColourId, juce::Colours::white);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, c.withAlpha(0.35f));
        setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour(juce::Label::textColourId, juce::Colour(0xffe8edf5));
        setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour(juce::TextButton::textColourOffId, juce::Colour(0xffdfe5ee));
        setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        setColour(juce::ToggleButton::textColourId, juce::Colours::white);
        setColour(juce::ToggleButton::tickColourId, c);
    }

    juce::Font getLabelFont(juce::Label&) override { return juce::Font(28.f); }
    juce::Font getComboBoxFont(juce::ComboBox&) override { return juce::Font(30.f); }
    juce::Font getPopupMenuFont() override { return juce::Font(popupFont); }
    juce::Font getTextButtonFont(juce::TextButton&, int h) override { return juce::Font(juce::jmin(34.f, h * 0.45f), juce::Font::bold); }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        auto b = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h).reduced(8.f);
        const float r = juce::jmin(b.getWidth(), b.getHeight()) * 0.5f; auto c = b.getCentre();
        const float ang = a0 + pos * (a1 - a0);
        juce::Path track; track.addCentredArc(c.x, c.y, r, r, 0.f, a0, a1, true);
        g.setColour(juce::Colour(0xff14161a)); g.strokePath(track, juce::PathStrokeType(7.f));
        juce::Path val; val.addCentredArc(c.x, c.y, r, r, 0.f, a0, ang, true);
        g.setColour(accent); g.strokePath(val, juce::PathStrokeType(7.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const float kr = r * 0.72f;
        juce::ColourGradient body(juce::Colour(0xff737984), c.x - kr * 0.5f, c.y - kr * 0.7f, juce::Colour(0xff0a0b0d), c.x + kr * 0.6f, c.y + kr, true);
        g.setGradientFill(body); g.fillEllipse(c.x - kr, c.y - kr, kr * 2, kr * 2);
        g.setColour(juce::Colours::black); g.drawEllipse(c.x - kr, c.y - kr, kr * 2, kr * 2, 2.f);
        // traveling specular glint
        const float sa = time * 0.8f + (float) (s.getName().hashCode() % 100) * 0.31f;
        const float br = std::pow(juce::jmax(0.f, std::sin(sa * 1.7f)), 12.f);
        const float hx = c.x + std::cos(sa) * kr * 0.78f, hy = c.y + std::sin(sa) * kr * 0.78f;
        juce::ColourGradient hl(juce::Colours::white.withAlpha(0.15f + 0.6f * br), hx, hy, juce::Colours::transparentWhite, hx + kr * 0.6f, hy, true);
        g.setGradientFill(hl); g.fillEllipse(c.x - kr, c.y - kr, kr * 2, kr * 2);
        juce::Path ind; ind.addRoundedRectangle(-3.f, -kr, 6.f, kr * 0.45f, 2.f);
        g.setColour(juce::Colours::white); g.fillPath(ind, juce::AffineTransform::rotation(ang).translated(c.x, c.y));
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool hi, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced(1.f);
        const bool on = b.getToggleState();
        juce::ColourGradient gr(juce::Colour(on ? 0xff3a3f48 : 0xff23262c), 0, r.getY(), juce::Colour(0xff0a0b0d), 0, r.getBottom(), false);
        g.setGradientFill(gr); g.fillRoundedRectangle(r, 8.f);
        g.setColour(on ? accent : accent.withAlpha(hi || down ? 0.8f : 0.35f)); g.drawRoundedRectangle(r, 8.f, on ? 3.f : 1.8f);
    }
};
