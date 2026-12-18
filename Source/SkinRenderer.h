#pragma once
#include <JuceHeader.h>

// Real-time skin: Black Dragon scaled carbon + traveling jewelry/metal scintillation,
// Aura void (glass orbs, pillars, dust, waves) and five Matrix-code variants.
class SkinRenderer
{
public:
    SkinRenderer();
    void paint(juce::Graphics& g, juce::Rectangle<float> area, double t, int skin, float shine);

private:
    struct Facet { float x, y, phase, speed, size, sharp; int tint; };
    struct Orb   { float x, y, r, sx, sy, ph; juce::Colour c; };
    struct Dust  { float x, y, sp, ph, sz; };
    struct Col   { float x, speed, off; int len; float flick; int idx; };

    void buildCarbon();
    void drawCarbon(juce::Graphics&, juce::Rectangle<float>, float opacity);
    void drawSweeps(juce::Graphics&, juce::Rectangle<float>, double t, float shine);
    void drawGlints(juce::Graphics&, juce::Rectangle<float>, double t, float shine);
    void drawAura(juce::Graphics&, juce::Rectangle<float>, double t);
    void drawMatrix(juce::Graphics&, juce::Rectangle<float>, double t, int skin);

    std::vector<Facet> facets, freeFacets;
    std::vector<Orb> orbs; std::vector<Dust> dust; std::vector<Col> cols;
    juce::StringArray glyphs[5];
    juce::Image carbon;
};
