#pragma once
#include <JuceHeader.h>
#include <map>

struct Preset
{
    juce::String name, category;
    std::map<juce::String, float> values;
};

std::vector<Preset> buildFactoryPresets();
void appendUniverseXPresets(std::vector<Preset>& out);
