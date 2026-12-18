#pragma once
#include <JuceHeader.h>
#include <set>
#include <array>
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
    void applyUniverse();

    float getOutLevel() const { return outLevel.load(); }
    void setScPoint(int i, float v) { scCurve[(size_t) juce::jlimit(0, 31, i)].store(juce::jlimit(0.f, 1.f, v)); }
    float getScPoint(int i) const { return scCurve[(size_t) juce::jlimit(0, 31, i)].load(); }

    juce::UndoManager undoManager;
    ParamCache pc;
    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    juce::MidiMessageCollector collector;      // wheels / external UI events
    SampleLibrary library;
    std::vector<Preset> presets;
    int currentPreset = -1;
    juce::String currentSampleName, currentSamplePath;
    int univSource = 0, univChar = 0, univBeh = 6, univSpace = 2, univArt = 0, univSeed = 1;
    bool univActive = false;
    float uiZoom = 0.30f;   // stock interface size: 30%

private:
    struct StereoIIR
    {
        juce::IIRFilter l, r; float last = -1.f;
        void setHP(double sr, float f) { if (f != last) { last = f; auto c = juce::IIRCoefficients::makeHighPass(sr, f); l.setCoefficients(c); r.setCoefficients(c); } }
        void setLP(double sr, float f) { if (f != last) { last = f; auto c = juce::IIRCoefficients::makeLowPass(sr, f); l.setCoefficients(c); r.setCoefficients(c); } }
        void reset() { l.reset(); r.reset(); last = -1.f; }
    };

    void resetForPreset();
    void applyValues(const std::map<juce::String, float>&);
    void getTransport(double& bpm, double& ppq, bool& playing);
    void runArp(juce::MidiBuffer& midi, int n);
    int pickArpNote();

    TrinitySynth synth;
    SampleSlot slot;
    juce::AudioFormatManager formatManager;

    juce::dsp::Chorus<float> chorus;
    juce::Reverb reverb;
    juce::AudioBuffer<float> revBuf, delayBuf;
    StereoIIR fxHp, fxLp, outHp, dlHpF, dlLpF;
    juce::IIRFilter eqLowL, eqLowR, eqHighL, eqHighR;
    float lastLow = 999.f, lastHigh = 999.f;
    int delayWrite = 0; float delaySmoothL = 0.f, delaySmoothR = 0.f;

    std::array<std::atomic<float>, 32> scCurve;
    std::atomic<float> modWheel { 0.f }, outLevel { 0.f };
    double scSamples = 1e9, duckPhase = 0.0, wheelGain = 1.0;

    std::vector<int> arpHeld; std::set<int> arpDown;
    int arpSounding = -1, arpOffCountdown = -1, arpIndex = 0;
    double arpNextStep = 0.0;
    juce::Random arpRand;

    double sr = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrinityProcessor)
};
