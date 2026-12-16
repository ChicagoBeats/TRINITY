#include "Params.h"
using namespace juce;

const StringArray TrinityParams::waveNames   { "Sine", "Saw", "Square", "Triangle", "Noise", "Organ" };
const StringArray TrinityParams::filterNames { "Low Pass", "Band Pass", "High Pass" };
const StringArray TrinityParams::skinNames   { "Black Dragon", "Aura Void", "Matrix Green", "Matrix Red", "Matrix Cyan", "Matrix Gold", "Matrix Violet" };

namespace
{
    struct Def { const char* id; const char* name; float lo, hi, def, skew, step; };
    const Def defs[] = {
        { "osc1Level",  "Osc 1 Level", 0, 1, 0.8f, 1, 0 },
        { "osc2Level",  "Osc 2 Level", 0, 1, 0.5f, 1, 0 },
        { "osc2Semi",   "Osc 2 Semi", -24, 24, 0, 1, 1 },
        { "osc2Detune", "Osc 2 Detune", -100, 100, 8, 1, 0 },
        { "sampleLevel","Sample Level", 0, 1, 0, 1, 0 },
        { "transpose",  "Transpose", -24, 24, 0, 1, 1 },
        { "tune",       "Tune", -100, 100, 0, 1, 0 },
        { "vibDepth",   "Vibrato", 0, 1, 0, 1, 0 },
        { "vibRate",    "Vib Rate", 0.1f, 12, 5, 0.5f, 0 },
        { "cutoff",     "Cutoff", 20, 20000, 9000, 0.3f, 0 },
        { "reso",       "Resonance", 0.2f, 12, 0.8f, 0.5f, 0 },
        { "fEnvAmt",    "Filter Env", -1, 1, 0.3f, 1, 0 },
        { "fAtk",       "F Attack", 0.001f, 5, 0.005f, 0.35f, 0 },
        { "fDec",       "F Decay", 0.001f, 5, 0.4f, 0.35f, 0 },
        { "fSus",       "F Sustain", 0, 1, 0.4f, 1, 0 },
        { "fRel",       "F Release", 0.001f, 5, 0.3f, 0.35f, 0 },
        { "aAtk",       "Attack", 0.001f, 5, 0.005f, 0.35f, 0 },
        { "aDec",       "Decay", 0.001f, 5, 0.3f, 0.35f, 0 },
        { "aSus",       "Sustain", 0, 1, 0.8f, 1, 0 },
        { "aRel",       "Release", 0.001f, 5, 0.25f, 0.35f, 0 },
        { "velocity",   "Velocity", 0, 1, 0.7f, 1, 0 },
        { "level",      "Level", 0, 1, 0.7f, 1, 0 },
        { "pan",        "Pan", -1, 1, 0, 1, 0 },
        { "chorusMix",  "Chorus", 0, 1, 0, 1, 0 },
        { "chorusRate", "Chorus Rate", 0.1f, 5, 0.8f, 0.5f, 0 },
        { "delayMix",   "Delay", 0, 1, 0, 1, 0 },
        { "delayTime",  "Delay Time", 0.02f, 1.0f, 0.35f, 0.6f, 0 },
        { "delayFb",    "Feedback", 0, 0.9f, 0.35f, 1, 0 },
        { "reverbMix",  "Reverb", 0, 1, 0.15f, 1, 0 },
        { "reverbSize", "Reverb Size", 0, 1, 0.6f, 1, 0 },
        { "eqLow",      "EQ Low", -12, 12, 0, 1, 0 },
        { "eqHigh",     "EQ High", -12, 12, 0, 1, 0 },
        { "shine",      "Shine", 0, 1, 1, 1, 0 },
    };
}

AudioProcessorValueTreeState::ParameterLayout TrinityParams::createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add(std::make_unique<AudioParameterChoice>("osc1Wave", "Osc 1 Wave", waveNames, 1));
    l.add(std::make_unique<AudioParameterChoice>("osc2Wave", "Osc 2 Wave", waveNames, 1));
    l.add(std::make_unique<AudioParameterChoice>("fType", "Filter Type", filterNames, 0));
    l.add(std::make_unique<AudioParameterChoice>("skin", "Skin", skinNames, 0));
    l.add(std::make_unique<AudioParameterBool>("sampleTrack", "Sample Keytrack", true));
    for (auto& d : defs)
        l.add(std::make_unique<AudioParameterFloat>(d.id, d.name,
              NormalisableRange<float>(d.lo, d.hi, d.step, d.skew), d.def));
    return l;
}
