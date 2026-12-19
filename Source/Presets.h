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
    juce::String use;     // what the sound is for: Hook, Intro, Drop, Chords, Bass or Loop (set in Presets.cpp)
    bool start = false;   // one of the "Play this first" sounds
};

const std::vector<Preset>& getFactoryPresets();
const juce::StringArray& getPresetCategories();
// Filters for the browser's "by use" view: All, Start (the "Play this first" sounds), then the uses.
const juce::StringArray& getPresetUses();
}
