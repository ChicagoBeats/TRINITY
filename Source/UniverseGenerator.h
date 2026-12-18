#pragma once
#include <JuceHeader.h>
#include <map>
#include "Presets.h"

// Universe generator: 280 hand-authored source recipes x 10 characters x 7 motions x 5 spaces x 4 articulations
// (392,000 deterministic combinations, each further varied by a reproducible seed).
namespace Universe
{
    struct Source { int dept; const char* name; std::vector<std::pair<const char*, float>> v; };

    extern const juce::StringArray deptNames, characters, behaviors, spaces, articulations;
    const std::vector<Source>& sources();
    juce::String fidelityText(int dept);
    // Any axis < 0 leaves that axis untouched; seed < 0 disables the micro-variation.
    std::map<juce::String, float> build(int source, int character, int behavior, int space, int articulation, int seed);
    void appendCore(std::vector<Preset>& out);   // the 280 un-modified source recipes as named presets
    constexpr long long totalCombinations = 280LL * 10 * 7 * 5 * 4;
}
