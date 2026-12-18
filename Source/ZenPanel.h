#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "TrinityLookAndFeel.h"

// Light/dark brushed-metal look used by the ZEN overlay: white glowing faders, embossed pill buttons.
class ZenLookAndFeel : public TrinityLookAndFeel
{
public:
    bool dark = false;
    ZenLookAndFeel() { applyMode(); }
    void setTheme(juce::Colour a, bool d) { accent = a; dark = d; applyMode(); }
    void applyMode();

    juce::Font getLabelFont(juce::Label& l) override { return l.getProperties().contains("big") ? juce::Font(34.f, juce::Font::bold) : juce::Font(21.f); }
    juce::Font getComboBoxFont(juce::ComboBox&) override { return juce::Font(24.f); }
    juce::Font getTextButtonFont(juce::TextButton&, int h) override { return juce::Font(juce::jmin(24.f, h * 0.5f), juce::Font::bold); }
    int getSliderThumbRadius(juce::Slider&) override { return 15; }
    void drawLinearSlider(juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos, const juce::Slider::SliderStyle, juce::Slider&) override;
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool hi, bool down) override;
};

class ScEditor;

// Secondary "deep sound design" interface: every engine control on one screen, with a glowing animated sphere.
class ZenPanel : public juce::Component
{
public:
    explicit ZenPanel(TrinityProcessor&);
    ~ZenPanel() override;

    void paint(juce::Graphics&) override;
    void tick(double t);
    void updatePopupScale();
    void refreshLabels();

    std::function<void()> onBack, onZoom;

private:
    struct Fader { juce::Slider s; juce::Label l; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a; };
    struct Knob  { juce::Slider s; juce::Label l; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a; };
    struct Tog   { juce::TextButton b; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> a; };
    struct Combo { juce::ComboBox c; juce::Label l; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> a; };

    static juce::Rectangle<int> R(float x, float y, float w, float h);
    void addFader(const juce::String& id, const juce::String& label, float x, float y, float w, float h);
    void addKnob(const juce::String& id, const juce::String& label, float x, float y);
    juce::TextButton& addTog(const juce::String& id, const juce::String& text, float x, float y, float w, float h);
    void addCombo(const juce::String& id, const juce::String& label, float x, float y, float w, float h);
    void setupButton(juce::TextButton& b, const juce::String& text, float x, float y, float w, float h);
    void showPresetMenu();
    void showVelocityMenu();
    void applyTheme();
    void sendWheel(bool pitch, float v);

    TrinityProcessor& proc;
    ZenLookAndFeel zlnf;
    std::vector<std::unique_ptr<Fader>> faders; std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Tog>> togs; std::vector<std::unique_ptr<Combo>> combos;
    juce::TextButton aboutBtn, loadBtn, zoomBtn, sphereBtn, undoBtn, redoBtn, modeBtn, backBtn, scCurveBtn, velBtn;
    juce::Label presetLabel, pitchLbl, modLbl;
    juce::Slider pitchWheel, modWheel;
    juce::MidiKeyboardComponent keyboard;
    std::unique_ptr<ScEditor> scEditor;
    double time = 0.0; float level = 0.f; int theme = 0; bool dark = false;
};
