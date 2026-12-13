#pragma once
#include <juce_core/juce_core.h>
#include <vector>
#include <utility>

namespace lumen
{
struct Preset
{
    juce::String name;
    juce::String category;
    std::vector<std::pair<juce::String, float>> values; // overrides on top of parameter defaults
};

const std::vector<Preset>& getFactoryPresets();
const juce::StringArray& getPresetCategories();
}
