#pragma once
#include <JuceHeader.h>

#define TRIN_PARAMS(X) \
 X(osc1Wave) X(osc1Level) X(osc2Wave) X(osc2Level) X(osc2Semi) X(osc2Detune) X(sampleLevel) X(sampleTrack) \
 X(transpose) X(tune) X(vibDepth) X(vibRate) \
 X(fType) X(cutoff) X(reso) X(fEnvAmt) X(fAtk) X(fDec) X(fSus) X(fRel) \
 X(aAtk) X(aDec) X(aSus) X(aRel) X(velocity) X(level) X(pan) \
 X(chorusMix) X(chorusRate) X(delayMix) X(delayTime) X(delayFb) X(reverbMix) X(reverbSize) X(eqLow) X(eqHigh) \
 X(skin) X(shine)

struct ParamCache
{
#define X(n) std::atomic<float>* n = nullptr;
    TRIN_PARAMS(X)
#undef X
    void bind(juce::AudioProcessorValueTreeState& a)
    {
#define X(n) n = a.getRawParameterValue(#n);
        TRIN_PARAMS(X)
#undef X
    }
};

namespace TrinityParams
{
    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    extern const juce::StringArray waveNames, filterNames, skinNames;
}
