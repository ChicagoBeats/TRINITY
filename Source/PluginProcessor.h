#pragma once
#include <JuceHeader.h>
#include "Params.h"
#include "Voice.h"
#include "Presets.h"
#include "SampleLibrary.h"
#include "UniverseGenerator.h"

class TrinityProcessor : public juce::AudioProcessor
{
public:
    TrinityProcessor();
    ~TrinityProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Trinity"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    void loadSampleFile(const juce::File&);
    void clearSample();
    void applyPreset(int index);
    void applyUniverse();   // builds a patch from the 5 selectors below + seed

    ParamCache pc;
    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    SampleLibrary library;
    std::vector<Preset> presets;
    int currentPreset = -1;
    juce::String currentSampleName, currentSamplePath;
    int univSource = 0, univChar = 0, univBeh = 6, univSpace = 2, univArt = 0, univSeed = 1;
    bool univActive = false;
    float uiZoom = 0.30f;   // stock interface size: 30%

private:
    void resetForPreset();
    void applyValues(const std::map<juce::String, float>&);
    juce::Synthesiser synth;
    SampleSlot slot;
    juce::AudioFormatManager formatManager;

    juce::dsp::Chorus<float> chorus;
    juce::Reverb reverb;
    juce::IIRFilter eqLowL, eqLowR, eqHighL, eqHighR;
    float lastLow = 999.f, lastHigh = 999.f;
    juce::AudioBuffer<float> delayBuf;
    int delayWrite = 0; float delaySmooth = 0.f;
    double sr = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrinityProcessor)
};
