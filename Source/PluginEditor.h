#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "SkinRenderer.h"
#include "TrinityLookAndFeel.h"
#include "EnvelopeView.h"

// Fixed-size design surface (2400x1200) that the editor scales with a transform.
class TrinityPanel : public juce::Component
{
public:
    static constexpr int W = 2400, H = 1200;
    TrinityPanel(TrinityProcessor&, TrinityLookAndFeel&);

    void paint(juce::Graphics&) override;
    void resized() override;
    void tick(double t);
    void updatePopupScale();   // keeps drop-down menus a fixed, readable on-screen size at any zoom
    void handleDrop(const juce::StringArray& files);

private:
    struct Knob  { juce::Slider s; juce::Label l; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att; };
    struct Combo { juce::ComboBox c; juce::Label l; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att; };
    struct Page  { std::vector<std::unique_ptr<Knob>> knobs; std::vector<std::unique_ptr<Combo>> combos; };

    void buildPage(int index, const std::vector<juce::String>& ids);
    void showPage(int index);
    void layoutPage();
    void applySkinColours();
    void updateLabels();
    void showPresetMenu();
    void showSampleMenu();
    void universeChanged();
    void randomizeUniverse();
    void updateUniverseInfo();

    TrinityProcessor& proc;
    TrinityLookAndFeel& lnf;
    SkinRenderer skin;
    double time = 0.0;
    int lastSkin = -1, page = 0;

    std::vector<Page> pages;
    juce::OwnedArray<juce::TextButton> tabs;
    juce::TextButton presetBtn, presetPrev { "<" }, presetNext { ">" }, sampleBtn;
    juce::ToggleButton trackToggle { "Sample follows keyboard pitch" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> trackAtt;
    EnvelopeView filterEnv, ampEnv;
    juce::MidiKeyboardComponent keyboard;
    juce::ComboBox uSource, uChar, uBeh, uSpace, uArt;
    juce::Label uLbl[5], uInfo;
    juce::TextButton uRandom { "RANDOMIZE" };
    bool univBusy = false;
    std::unique_ptr<juce::FileChooser> chooser;
    std::vector<juce::File> menuFiles;
};

class TrinityEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit TrinityEditor(TrinityProcessor&);
    ~TrinityEditor() override;
    void paint(juce::Graphics&) override {}
    void resized() override;
    bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
    void filesDropped(const juce::StringArray& f, int, int) override { panel.handleDrop(f); }

private:
    void timerCallback() override;
    void setZoom(float z);

    TrinityProcessor& proc;
    TrinityLookAndFeel lnf;
    TrinityPanel panel;
    juce::TextButton zoomOut { "-" }, zoomIn { "+" }, zoomReset { "30%" };
    juce::ComponentBoundsConstrainer constrainer;
    std::unique_ptr<juce::ResizableCornerComponent> resizer;
    double t0 = juce::Time::getMillisecondCounterHiRes();
};
