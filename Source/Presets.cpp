#include "Presets.h"

#ifndef LUMEN_TRIAL
 #define LUMEN_TRIAL 0
#endif

// Values use real units: waves 0 sine, 1 triangle, 2 saw, 3 square; times in seconds;
// detune in cents; oscBOct in octaves; cutoff in Hz; fenv -1..1; everything else 0..1.
// fmRatio is an index into: 0.5, 1, 2, 3, 3.5, 4, 5, 7, 9, 14
// Anything not listed uses the parameter's default (see PluginProcessor.cpp).
namespace lumen
{
const juce::StringArray& getPresetCategories()
{
    static const juce::StringArray cats { "All", "Rage", "Basic", "Keys", "Bells", "Pads", "Leads", "Bass", "Plucks", "Arps" };
    return cats;
}

const juce::StringArray& getPresetUses()
{
    static const juce::StringArray uses { "All", "Start", "Hook", "Intro", "Drop", "Chords", "Bass", "Loop" };
    return uses;
}

namespace
{
// What each sound is for. Sounds not listed here get a use from their category.
void applyTags (std::vector<Preset>& presets)
{
    struct Override { const char* name; const char* use; };
    static const Override overrides[] = {
        { "Rage Stab", "Drop" }, { "Rage Pluck", "Drop" }, { "Glitch Stab", "Drop" }, { "Rage Brass", "Drop" }, { "Analog Brass", "Drop" },
        { "Rage Bell", "Intro" }, { "Ghost Keys", "Intro" }, { "Evil Pad", "Intro" }, { "Basic FM Bell", "Intro" },
        { "Dusty Guitar", "Intro" }, { "Glass Pluck", "Intro" }, { "Triangle Pluck", "Intro" },
        { "Analog Strings", "Chords" }, { "Warm Pad", "Chords" }, { "Basic Organ", "Chords" }, { "Basic Clav", "Chords" }, { "Basic E-Piano", "Chords" },
        { "Rage 808", "Bass" }, { "Distorted Bass", "Bass" }, { "Basic Sub Bass", "Bass" }, { "Saw Bass", "Bass" }, { "Square Bass", "Bass" },
        { "Acid Bass", "Bass" }, { "Wide Reese", "Bass" },
    };
    // The "Play this first" sounds: a quick tour of what Lumen does best.
    static const char* const startNames[] = {
        "Rage Lead", "Hyper Lead", "Rage Bell", "Rage Stab", "808 Sub Glide",
        "Ghost Keys", "Crystal EP", "Midnight Haze", "Hyper Arp", "Dream Plugg" };

    for (auto& p : presets)
    {
        if (p.category == "Keys" || p.category == "Pads") p.use = "Chords";
        else if (p.category == "Bells" || p.category == "Plucks") p.use = "Intro";
        else if (p.category == "Bass") p.use = "Bass";
        else if (p.category == "Arps") p.use = "Loop";
        else p.use = "Hook";
        for (const auto& o : overrides) if (p.name == o.name) p.use = o.use;
        for (const char* n : startNames) if (p.name == n) p.start = true;
    }
}

// Every preset in the full version. The free trial only offers the ones listed in trialNames() (a taste of each category).
const std::vector<Preset>& allPresets()
{
    static std::vector<Preset> presets =
    {
        // ---------------- RAGE (thick, bright, driven synths for rage and hyperpop trap) ----------------
        // Stacked detuned saws (Unison), glide, hard drive. Mostly dry.
        { "Rage Lead", "Rage", {
            {"oscAWave",2},{"oscALevel",0.9f},{"unison",5},{"uniDetune",0.5f},
            {"oscBWave",2},{"oscBOct",1},{"oscBDetune",9},{"oscBMix",0.3f},
            {"mono",1},{"glide",0.04f},{"ladder",1},
            {"cutoff",6500},{"res",0.15f},{"fenv",0.25f},{"keyTrack",0.8f},
            {"aA",0.003f},{"aD",0.3f},{"aS",0.9f},{"aR",0.12f},{"fD",0.3f},{"fS",0.6f},
            {"lfoRate",6},{"lfoDelay",0.3f},{"lfoPitch",0.12f},
            {"width",0},{"drive",0.55f},{"chorus",0.2f},{"reverbMix",0.06f},{"delayMix",0} } },

        { "Hyper Lead", "Rage", {
            {"oscAWave",2},{"oscALevel",1},{"unison",7},{"uniDetune",0.7f},
            {"oscBWave",3},{"oscBDetune",12},{"oscBMix",0.3f},
            {"mono",1},{"glide",0.03f},
            {"cutoff",9000},{"res",0.1f},{"fenv",0.15f},{"keyTrack",0.8f},
            {"aA",0.003f},{"aD",0.3f},{"aS",0.9f},{"aR",0.1f},
            {"width",0},{"drive",0.5f},{"chorus",0.25f},{"reverbMix",0.05f},{"delayMix",0} } },

        { "Rage Stab", "Rage", {
            {"oscAWave",2},{"oscALevel",1},{"unison",5},{"uniDetune",0.45f},{"oscBMix",0},{"ladder",1},
            {"cutoff",2500},{"res",0.15f},{"fenv",0.6f},{"keyTrack",0.5f},
            {"aA",0.002f},{"aD",0.3f},{"aS",0.05f},{"aR",0.12f},{"fA",0.002f},{"fD",0.2f},{"fS",0.1f},
            {"width",0.8f},{"drive",0.4f},{"chorus",0.15f},{"reverbMix",0.05f},{"delayMix",0} } },

        { "Rage Pluck", "Rage", {
            {"oscAWave",2},{"oscALevel",1},{"unison",3},{"uniDetune",0.3f},{"oscBMix",0},
            {"cutoff",2200},{"res",0.2f},{"fenv",0.8f},{"keyTrack",0.6f},
            {"aA",0.001f},{"aD",0.3f},{"aS",0},{"aR",0.1f},{"fA",0.001f},{"fD",0.18f},{"fS",0},
            {"width",0.7f},{"drive",0.35f},{"chorus",0.15f},{"reverbMix",0.05f},{"delayMix",0} } },

        { "Rage Bell", "Rage", {
            {"oscAWave",0},{"oscALevel",0.3f},{"oscBMix",0},
            {"fmLevel",1},{"fmRatio",6},{"fmIndex",0.6f},{"fmDecay",1.2f},{"fmTine",0.5f},
            {"cutoff",12000},{"res",0},{"fenv",0},{"keyTrack",0},
            {"aA",0.001f},{"aD",1.4f},{"aS",0},{"aR",0.3f},
            {"width",0.6f},{"drive",0.25f},{"chorus",0.25f},{"reverbMix",0.08f},{"delayMix",0} } },

        { "Glass Rage", "Rage", {
            {"oscAWave",0},{"oscALevel",0.8f},{"oscBWave",1},{"oscBOct",2},{"oscBDetune",0},{"oscBMix",0.4f},
            {"fmLevel",0.5f},{"fmRatio",6},{"fmIndex",0.35f},{"fmDecay",0.8f},{"fmTine",0.4f},
            {"mono",1},{"glide",0.02f},
            {"cutoff",14000},{"res",0},{"fenv",0},{"keyTrack",0.5f},
            {"aA",0.002f},{"aD",0.4f},{"aS",0.8f},{"aR",0.15f},
            {"width",0},{"drive",0.1f},{"chorus",0.3f},{"reverbMix",0.06f},{"delayMix",0} } },

        { "Wavy Lead", "Rage", {
            {"oscAWave",1},{"oscALevel",0.9f},{"unison",3},{"uniDetune",0.3f},
            {"oscBWave",2},{"oscBDetune",7},{"oscBMix",0.5f},
            {"mono",1},{"glide",0.08f},
            {"cutoff",4500},{"res",0.15f},{"fenv",0.2f},{"keyTrack",0.6f},
            {"aA",0.01f},{"aD",0.4f},{"aS",0.85f},{"aR",0.2f},
            {"lfoRate",6},{"lfoDelay",0.2f},{"lfoPitch",0.35f},
            {"width",0},{"drive",0.3f},{"chorus",0.35f},{"reverbMix",0.06f},{"delayMix",0} } },

        { "Alien Lead", "Rage", {
            {"oscAWave",3},{"oscALevel",0.7f},{"unison",3},{"uniDetune",0.4f},
            {"oscBWave",0},{"oscBOct",1},{"oscBDetune",0},{"oscBMix",0.3f},
            {"mono",1},{"glide",0.06f},{"ladder",1},
            {"cutoff",2800},{"res",0.45f},{"fenv",0.3f},{"keyTrack",0.6f},
            {"aA",0.005f},{"aD",0.4f},{"aS",0.8f},{"aR",0.15f},
            {"lfoRate",7},{"lfoCutoff",0.4f},{"lfoPitch",0.1f},
            {"width",0},{"drive",0.35f},{"chorus",0.2f},{"reverbMix",0.05f},{"delayMix",0} } },

        { "Siren Lead", "Rage", {
            {"oscAWave",2},{"oscALevel",1},{"unison",2},{"uniDetune",0.2f},{"oscBMix",0},
            {"mono",1},{"glide",0.25f},
            {"cutoff",7000},{"res",0.1f},{"fenv",0},{"keyTrack",0.8f},
            {"aA",0.01f},{"aD",0.3f},{"aS",1},{"aR",0.2f},
            {"lfoRate",3},{"lfoDelay",0},{"lfoPitch",0.6f},
            {"width",0},{"drive",0.3f},{"chorus",0.1f},{"reverbMix",0.04f},{"delayMix",0} } },

        { "Chip Rage", "Rage", {
            {"oscAWave",3},{"oscALevel",1},{"oscBWave",3},{"oscBOct",1},{"oscBDetune",0},{"oscBMix",0.4f},
            {"mono",1},{"glide",0.01f},
            {"cutoff",9000},{"res",0},{"fenv",0},{"keyTrack",1},
            {"aA",0.001f},{"aD",0.2f},{"aS",0.8f},{"aR",0.06f},
            {"width",0},{"drive",0.3f},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        { "Glitch Stab", "Rage", {
            {"oscAWave",3},{"oscALevel",0.9f},{"unison",3},{"uniDetune",0.5f},{"oscBMix",0},{"ladder",1},
            {"cutoff",3500},{"res",0.3f},{"fenv",0.5f},{"keyTrack",0.5f},
            {"aA",0.001f},{"aD",0.15f},{"aS",0},{"aR",0.06f},{"fA",0.001f},{"fD",0.12f},{"fS",0},
            {"width",0.8f},{"drive",0.45f},{"chorus",0},{"reverbMix",0.03f},{"delayMix",0} } },

        { "Rage Brass", "Rage", {
            {"oscAWave",2},{"oscALevel",0.8f},{"unison",5},{"uniDetune",0.35f},
            {"oscBWave",2},{"oscBDetune",7},{"oscBMix",0.4f},{"ladder",1},
            {"cutoff",1500},{"res",0.15f},{"fenv",0.75f},{"keyTrack",0.5f},
            {"aA",0.03f},{"aD",0.4f},{"aS",0.8f},{"aR",0.15f},{"fA",0.06f},{"fD",0.35f},{"fS",0.5f},
            {"width",0.6f},{"drive",0.45f},{"chorus",0.2f},{"reverbMix",0.05f},{"delayMix",0} } },

        { "Evil Pad", "Rage", {
            {"oscAWave",2},{"oscALevel",0.7f},{"unison",5},{"uniDetune",0.6f},{"oscBMix",0},{"ladder",1},
            {"cutoff",900},{"res",0.2f},{"fenv",0.3f},{"keyTrack",0.5f},
            {"aA",0.6f},{"aD",1.0f},{"aS",0.85f},{"aR",1.0f},{"fA",0.8f},{"fD",1.2f},{"fS",0.6f},
            {"lfoRate",0.25f},{"lfoCutoff",0.15f},
            {"width",0.9f},{"drive",0.2f},{"chorus",0.5f},{"reverbMix",0.12f},{"delayMix",0} } },

        { "Ghost Keys", "Rage", {
            {"oscAWave",1},{"oscALevel",0.3f},{"oscBMix",0},
            {"fmLevel",1},{"fmRatio",1},{"fmIndex",0.25f},{"fmDecay",1.4f},{"fmTine",0.3f},
            {"cutoff",5000},{"res",0},{"fenv",0.1f},{"keyTrack",0.3f},
            {"aA",0.002f},{"aD",2.0f},{"aS",0.15f},{"aR",0.35f},
            {"tremDepth",0.3f},{"tremRate",4.5f},
            {"width",0.7f},{"drive",0.1f},{"chorus",0.6f},{"reverbMix",0.12f},{"delayMix",0} } },

        { "Rage 808", "Rage", {
            {"oscAWave",0},{"oscALevel",1},{"oscBWave",3},{"oscBOct",-1},{"oscBDetune",0},{"oscBMix",0.15f},
            {"mono",1},{"glide",0.12f},
            {"cutoff",1500},{"res",0},{"fenv",0},{"keyTrack",0},
            {"aA",0.002f},{"aD",2.4f},{"aS",0.5f},{"aR",0.3f},
            {"width",0},{"drive",0.75f},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        { "Distorted Bass", "Rage", {
            {"oscAWave",2},{"oscALevel",0.9f},{"unison",3},{"uniDetune",0.25f},{"oscBMix",0},{"sub",0.5f},
            {"mono",1},{"ladder",1},
            {"cutoff",450},{"res",0.3f},{"fenv",0.5f},{"keyTrack",0.4f},
            {"aA",0.003f},{"aD",0.4f},{"aS",0.8f},{"aR",0.08f},{"fD",0.25f},{"fS",0.2f},
            {"width",0},{"drive",0.8f},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        // ---------------- BASIC (clean starting points, no reverb or delay) ----------------
        // Inspired by the plain lead / bass / pad / pluck / brass / organ families found in Serum 2 and Analog Lab.
        { "Basic Saw Lead", "Basic", {
            {"oscAWave",2},{"oscALevel",1},{"oscBMix",0},{"mono",1},{"glide",0.02f},
            {"cutoff",5000},{"res",0.12f},{"fenv",0.15f},{"keyTrack",0.6f},
            {"aA",0.004f},{"aD",0.3f},{"aS",0.85f},{"aR",0.1f},{"fD",0.3f},{"fS",0.6f},
            {"lfoRate",5.5f},{"lfoDelay",0.4f},{"lfoPitch",0.15f},
            {"width",0},{"drive",0},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        { "Basic Square Lead", "Basic", {
            {"oscAWave",3},{"oscALevel",0.8f},{"oscBMix",0},{"mono",1},{"glide",0.02f},
            {"cutoff",3500},{"res",0.15f},{"fenv",0.25f},{"keyTrack",0.6f},
            {"aA",0.004f},{"aD",0.3f},{"aS",0.8f},{"aR",0.1f},{"fD",0.3f},{"fS",0.5f},
            {"lfoRate",5.5f},{"lfoDelay",0.4f},{"lfoPitch",0.15f},
            {"width",0},{"drive",0},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        { "Basic Sine", "Basic", {
            {"oscAWave",0},{"oscALevel",1},{"oscBMix",0},
            {"cutoff",14000},{"res",0},{"fenv",0},{"keyTrack",0},
            {"aA",0.005f},{"aD",0.5f},{"aS",0.9f},{"aR",0.15f},
            {"width",0},{"drive",0},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        { "Basic Triangle", "Basic", {
            {"oscAWave",1},{"oscALevel",1},{"oscBMix",0},
            {"cutoff",9000},{"res",0},{"fenv",0},{"keyTrack",0.3f},
            {"aA",0.005f},{"aD",0.5f},{"aS",0.9f},{"aR",0.15f},
            {"width",0},{"drive",0},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        { "Fat Saw Lead", "Basic", {
            {"oscAWave",2},{"oscALevel",0.6f},{"oscBWave",2},{"oscBDetune",18},{"oscBMix",0.8f},{"sub",0.1f},
            {"mono",1},{"glide",0.03f},{"ladder",1},
            {"cutoff",6000},{"res",0.1f},{"fenv",0.2f},{"keyTrack",0.6f},
            {"aA",0.01f},{"aD",0.4f},{"aS",0.8f},{"aR",0.15f},{"fD",0.4f},{"fS",0.5f},
            {"width",0.8f},{"drive",0.1f},{"chorus",0.25f},{"reverbMix",0},{"delayMix",0} } },

        { "Pluck Lead", "Basic", {
            {"oscAWave",2},{"oscALevel",0.9f},{"oscBWave",3},{"oscBMix",0.3f},{"oscBDetune",4},
            {"mono",1},
            {"cutoff",1500},{"res",0.2f},{"fenv",0.75f},{"keyTrack",0.5f},
            {"aA",0.002f},{"aD",0.35f},{"aS",0},{"aR",0.15f},{"fA",0.002f},{"fD",0.22f},{"fS",0},
            {"width",0.3f},{"drive",0},{"chorus",0.15f},{"reverbMix",0},{"delayMix",0} } },

        { "Analog Brass", "Basic", {
            {"oscAWave",2},{"oscALevel",0.7f},{"oscBWave",2},{"oscBDetune",6},{"oscBMix",0.7f},{"ladder",1},
            {"cutoff",900},{"res",0.15f},{"fenv",0.7f},{"keyTrack",0.5f},
            {"aA",0.05f},{"aD",0.4f},{"aS",0.8f},{"aR",0.15f},{"fA",0.08f},{"fD",0.5f},{"fS",0.55f},
            {"width",0.5f},{"drive",0.1f},{"chorus",0.2f},{"reverbMix",0},{"delayMix",0} } },

        { "Analog Strings", "Basic", {
            {"oscAWave",2},{"oscALevel",0.7f},{"oscBWave",2},{"oscBDetune",9},{"oscBMix",0.7f},
            {"cutoff",3000},{"res",0.05f},{"fenv",0.1f},{"keyTrack",0.5f},
            {"aA",0.35f},{"aD",1.0f},{"aS",0.9f},{"aR",0.4f},{"fA",0.4f},{"fD",1.0f},{"fS",0.7f},
            {"lfoRate",5.0f},{"lfoDelay",0.8f},{"lfoPitch",0.1f},
            {"width",0.9f},{"drive",0},{"chorus",0.55f},{"reverbMix",0},{"delayMix",0} } },

        { "Warm Pad", "Basic", {
            {"oscAWave",1},{"oscALevel",0.7f},{"oscBWave",2},{"oscBDetune",12},{"oscBMix",0.5f},
            {"cutoff",1400},{"res",0.08f},{"fenv",0.2f},
            {"aA",1.0f},{"aD",1.5f},{"aS",0.85f},{"aR",0.8f},{"fA",1.2f},{"fD",1.5f},{"fS",0.6f},
            {"lfoRate",0.3f},{"lfoCutoff",0.1f},
            {"width",0.9f},{"drive",0},{"chorus",0.45f},{"reverbMix",0},{"delayMix",0} } },

        { "Basic Sub Bass", "Basic", {
            {"oscAWave",0},{"oscALevel",1},{"oscBMix",0},{"mono",1},
            {"cutoff",1500},{"res",0},{"fenv",0},{"keyTrack",0},
            {"aA",0.003f},{"aD",0.8f},{"aS",0.9f},{"aR",0.08f},
            {"width",0},{"drive",0.05f},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        { "Saw Bass", "Basic", {
            {"oscAWave",2},{"oscALevel",0.8f},{"oscBWave",3},{"oscBOct",-1},{"oscBDetune",0},{"oscBMix",0.4f},
            {"mono",1},{"ladder",1},
            {"cutoff",500},{"res",0.25f},{"fenv",0.55f},{"keyTrack",0.4f},
            {"aA",0.003f},{"aD",0.4f},{"aS",0.8f},{"aR",0.08f},{"fD",0.25f},{"fS",0.15f},
            {"width",0},{"drive",0.15f},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        { "Square Bass", "Basic", {
            {"oscAWave",3},{"oscALevel",0.7f},{"oscBMix",0},{"sub",0.5f},{"mono",1},
            {"cutoff",700},{"res",0.1f},{"fenv",0.35f},{"keyTrack",0.4f},
            {"aA",0.003f},{"aD",0.5f},{"aS",0.8f},{"aR",0.08f},{"fD",0.25f},{"fS",0.3f},
            {"width",0},{"drive",0.1f},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        { "Acid Bass", "Basic", {
            {"oscAWave",2},{"oscALevel",1},{"oscBMix",0},{"mono",1},{"glide",0.05f},{"ladder",1},
            {"cutoff",380},{"res",0.7f},{"fenv",0.85f},{"keyTrack",0.4f},
            {"aA",0.003f},{"aD",0.3f},{"aS",0.6f},{"aR",0.08f},{"fD",0.18f},{"fS",0},
            {"width",0},{"drive",0.3f},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        { "Wide Reese", "Basic", {
            {"oscAWave",2},{"oscALevel",0.7f},{"oscBWave",2},{"oscBDetune",25},{"oscBMix",1},{"sub",0.4f},
            {"mono",1},{"ladder",1},
            {"cutoff",450},{"res",0.2f},{"fenv",0.2f},{"keyTrack",0.3f},
            {"aA",0.004f},{"aD",0.6f},{"aS",0.85f},{"aR",0.1f},{"fD",0.5f},{"fS",0.4f},
            {"width",0},{"drive",0.3f},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        { "Saw Pluck", "Basic", {
            {"oscAWave",2},{"oscALevel",0.9f},{"oscBWave",2},{"oscBDetune",8},{"oscBMix",0.4f},
            {"cutoff",1200},{"res",0.15f},{"fenv",0.7f},{"keyTrack",0.5f},
            {"aA",0.001f},{"aD",0.5f},{"aS",0},{"aR",0.15f},{"fA",0.001f},{"fD",0.25f},{"fS",0},
            {"width",0.4f},{"drive",0},{"chorus",0.1f},{"reverbMix",0},{"delayMix",0} } },

        { "Pulse Pluck", "Basic", {
            {"oscAWave",3},{"oscALevel",0.7f},{"oscBWave",1},{"oscBOct",1},{"oscBDetune",0},{"oscBMix",0.3f},
            {"cutoff",1800},{"res",0.15f},{"fenv",0.6f},{"keyTrack",0.5f},
            {"aA",0.001f},{"aD",0.35f},{"aS",0},{"aR",0.12f},{"fA",0.001f},{"fD",0.2f},{"fS",0},
            {"width",0.3f},{"drive",0},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        { "Basic Organ", "Basic", {
            {"oscAWave",0},{"oscALevel",0.8f},{"oscBWave",0},{"oscBOct",1},{"oscBDetune",0},{"oscBMix",0.5f},{"sub",0.6f},
            {"cutoff",14000},{"res",0},{"fenv",0},{"keyTrack",0},
            {"aA",0.005f},{"aD",0.1f},{"aS",1},{"aR",0.06f},
            {"tremDepth",0.25f},{"tremRate",6},
            {"width",0.3f},{"drive",0.15f},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        { "Basic Clav", "Basic", {
            {"oscAWave",3},{"oscALevel",0.7f},{"oscBWave",1},{"oscBOct",1},{"oscBDetune",0},{"oscBMix",0.3f},
            {"cutoff",1800},{"res",0.2f},{"fenv",0.75f},{"keyTrack",0.6f},
            {"aA",0.002f},{"aD",0.35f},{"aS",0.1f},{"aR",0.08f},{"fA",0.001f},{"fD",0.15f},{"fS",0.1f},
            {"width",0.2f},{"drive",0.2f},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        { "Basic E-Piano", "Basic", {
            {"oscALevel",0},{"oscBMix",0},
            {"fmLevel",1},{"fmRatio",1},{"fmIndex",0.3f},{"fmDecay",1.0f},{"fmTine",0.4f},
            {"cutoff",8000},{"res",0},{"fenv",0.1f},{"keyTrack",0.2f},
            {"aA",0.002f},{"aD",2.0f},{"aS",0.15f},{"aR",0.25f},
            {"width",0.4f},{"drive",0},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        { "Basic FM Bell", "Basic", {
            {"oscALevel",0},{"oscBMix",0},
            {"fmLevel",1},{"fmRatio",5},{"fmIndex",0.5f},{"fmDecay",1.5f},{"fmTine",0.3f},
            {"cutoff",12000},{"res",0},{"fenv",0},{"keyTrack",0},
            {"aA",0.001f},{"aD",2.0f},{"aS",0},{"aR",0.6f},
            {"width",0.5f},{"drive",0},{"chorus",0},{"reverbMix",0},{"delayMix",0} } },

        // ---------------- KEYS (FM electric pianos) ----------------
        { "Crystal EP", "Keys", {
            {"oscALevel",0},{"oscBWave",0},{"oscBMix",0.18f},{"oscBOct",2},{"oscBDetune",3},
            {"fmLevel",1},{"fmRatio",1},{"fmIndex",0.45f},{"fmDecay",1.4f},{"fmTine",0.65f},
            {"cutoff",9000},{"res",0.05f},{"fenv",0.1f},{"keyTrack",0.2f},
            {"aA",0.002f},{"aD",3.5f},{"aS",0.15f},{"aR",0.245f},{"fD",1.0f},{"fS",0.5f},
            {"width",0.5f},{"tremDepth",0.15f},{"tremRate",3.5f},{"drive",0.05f},{"chorus",0.55f},
            {"delayMix",0.084f},{"delayTime",375},{"delayFb",0.3f},{"reverbMix",0.245f},{"reverbSize",0.7f} } },

        { "JV Stage EP", "Keys", {
            {"oscALevel",0},{"oscBMix",0},
            {"fmLevel",1},{"fmRatio",1},{"fmIndex",0.35f},{"fmDecay",1.0f},{"fmTine",0.45f},
            {"cutoff",6000},{"fenv",0.15f},{"keyTrack",0.25f},
            {"aA",0.002f},{"aD",3.0f},{"aS",0.2f},{"aR",0.175f},{"fD",0.8f},{"fS",0.4f},
            {"width",0.4f},{"tremDepth",0.35f},{"tremRate",4.2f},{"drive",0.15f},{"chorus",0.4f},
            {"reverbMix",0.175f},{"reverbSize",0.6f} } },

        { "Tine EP", "Keys", {
            {"oscALevel",0},{"oscBMix",0},
            {"fmLevel",1},{"fmRatio",1},{"fmIndex",0.55f},{"fmDecay",0.8f},{"fmTine",0.9f},
            {"cutoff",12000},{"fenv",0},{"keyTrack",0},
            {"aA",0.001f},{"aD",2.5f},{"aS",0.1f},{"aR",0.158f},
            {"width",0.45f},{"drive",0.05f},{"chorus",0.5f},{"reverbMix",0.21f},{"reverbSize",0.65f} } },

        { "Dyno EP", "Keys", {
            {"oscALevel",0},{"oscBMix",0},
            {"fmLevel",1},{"fmRatio",1},{"fmIndex",0.65f},{"fmDecay",0.5f},{"fmTine",1.0f},
            {"cutoff",10000},{"fenv",0},{"keyTrack",0},
            {"aA",0.001f},{"aD",2.2f},{"aS",0.12f},{"aR",0.14f},
            {"width",0.5f},{"tremDepth",0.45f},{"tremRate",5.5f},{"drive",0.3f},{"chorus",0.25f},
            {"delayMix",0.105f},{"delayTime",375},{"delayFb",0.3f},{"reverbMix",0.14f} } },

        { "Late Night Rhodes", "Keys", {
            {"oscALevel",0},{"oscBMix",0},
            {"fmLevel",1},{"fmRatio",1},{"fmIndex",0.3f},{"fmDecay",1.2f},{"fmTine",0.35f},
            {"cutoff",3500},{"fenv",0.25f},{"keyTrack",0.3f},
            {"aA",0.002f},{"aD",3.0f},{"aS",0.2f},{"aR",0.21f},{"fD",0.8f},{"fS",0.3f},
            {"width",0.4f},{"tremDepth",0.5f},{"tremRate",3.0f},{"drive",0.2f},{"chorus",0.45f},
            {"reverbMix",0.245f},{"reverbSize",0.65f} } },

        { "Toronto Keys", "Keys", {
            {"oscAWave",0},{"oscALevel",0.8f},{"oscBWave",1},{"oscBDetune",-8},{"oscBMix",0.6f},{"sub",0.1f},
            {"fmLevel",0.4f},{"fmRatio",1},{"fmIndex",0.25f},{"fmDecay",0.8f},{"fmTine",0.2f},
            {"cutoff",1800},{"res",0.08f},{"fenv",0.45f},
            {"aA",0.003f},{"aD",1.2f},{"aS",0.15f},{"aR",0.175f},{"fD",0.5f},{"fS",0.05f},
            {"drive",0.15f},{"chorus",0.3f},{"delayMix",0.14f},{"delayTime",500},{"delayFb",0.4f},
            {"reverbMix",0.28f},{"reverbSize",0.75f} } },

        { "Lumen Wurli", "Keys", {
            {"oscAWave",3},{"oscALevel",0.45f},{"oscBWave",1},{"oscBDetune",4},{"oscBMix",0.4f},
            {"fmLevel",0.6f},{"fmRatio",2},{"fmIndex",0.4f},{"fmDecay",0.6f},{"fmTine",0.2f},
            {"cutoff",1800},{"res",0.2f},{"fenv",0.4f},
            {"aA",0.003f},{"aD",1.2f},{"aS",0.25f},{"aR",0.122f},{"fD",0.35f},{"fS",0.1f},
            {"tremDepth",0.4f},{"tremRate",5.5f},{"drive",0.4f},{"chorus",0.25f},{"reverbMix",0.14f},{"reverbSize",0.5f} } },

        { "Glass Keys", "Keys", {
            {"oscALevel",0},{"oscBWave",0},{"oscBMix",0.25f},{"oscBOct",1},{"oscBDetune",4},
            {"fmLevel",1},{"fmRatio",2},{"fmIndex",0.4f},{"fmDecay",1.5f},{"fmTine",0.5f},
            {"cutoff",8000},{"fenv",0.05f},
            {"aA",0.002f},{"aD",2.5f},{"aS",0.25f},{"aR",0.35f},
            {"width",0.6f},{"chorus",0.6f},{"delayMix",0.14f},{"delayTime",500},{"delayFb",0.4f},
            {"reverbMix",0.315f},{"reverbSize",0.8f} } },

        // ---------------- BELLS ----------------
        { "Crystal Bell", "Bells", {
            {"oscALevel",0},{"oscBMix",0},
            {"fmLevel",1},{"fmRatio",4},{"fmIndex",0.6f},{"fmDecay",2.5f},{"fmTine",0.3f},
            {"cutoff",12000},{"fenv",0},{"keyTrack",0},
            {"aA",0.001f},{"aD",4.0f},{"aS",0},{"aR",0.875f},
            {"width",0.6f},{"chorus",0.3f},{"delayMix",0.175f},{"delayTime",500},{"delayFb",0.45f},
            {"reverbMix",0.35f},{"reverbSize",0.85f},{"master",-6} } },

        { "Music Box", "Bells", {
            {"oscALevel",0},{"oscBMix",0},
            {"fmLevel",1},{"fmRatio",6},{"fmIndex",0.35f},{"fmDecay",1.0f},{"fmTine",0.6f},
            {"cutoff",14000},{"fenv",0},{"keyTrack",0},
            {"aA",0.001f},{"aD",2.0f},{"aS",0},{"aR",0.525f},
            {"width",0.5f},{"chorus",0.2f},{"delayMix",0.105f},{"delayTime",375},{"delayFb",0.35f},
            {"reverbMix",0.315f},{"reverbSize",0.8f},{"master",-5} } },

        { "Glass Mallet", "Bells", {
            {"oscAWave",0},{"oscALevel",0.3f},{"oscBMix",0},
            {"fmLevel",1},{"fmRatio",5},{"fmIndex",0.5f},{"fmDecay",0.4f},{"fmTine",0.4f},
            {"cutoff",10000},{"fenv",0},
            {"aA",0.001f},{"aD",1.2f},{"aS",0},{"aR",0.28f},
            {"width",0.5f},{"chorus",0.3f},{"reverbMix",0.245f},{"reverbSize",0.7f} } },

        // ---------------- PADS ----------------
        { "Midnight Haze", "Pads", {
            {"oscAWave",2},{"oscALevel",0.6f},{"oscBWave",2},{"oscBDetune",14},{"oscBMix",0.9f},{"sub",0.15f},
            {"cutoff",1100},{"res",0.15f},{"fenv",0.3f},
            {"aA",1.4f},{"aD",2.0f},{"aS",0.8f},{"aR",0.84f},
            {"fA",1.8f},{"fD",2.5f},{"fS",0.5f},{"fR",0.7f},
            {"width",0.8f},{"drive",0.1f},{"chorus",0.7f},{"delayMix",0.105f},{"delayTime",600},{"delayFb",0.4f},
            {"reverbMix",0.35f},{"reverbSize",0.9f} } },

        { "OVO Strings", "Pads", {
            {"oscAWave",2},{"oscALevel",0.75f},{"oscBWave",3},{"oscBDetune",9},{"oscBMix",0.5f},
            {"cutoff",2200},{"res",0.1f},{"fenv",0.2f},
            {"aA",0.9f},{"aD",1.0f},{"aS",0.85f},{"aR",0.56f},
            {"fA",1.0f},{"fD",1.5f},{"fS",0.6f},
            {"width",0.8f},{"chorus",0.6f},{"reverbMix",0.315f},{"reverbSize",0.85f} } },

        { "Cold Shoulder", "Pads", {
            {"oscAWave",1},{"oscALevel",0.65f},{"oscBWave",2},{"oscBDetune",-12},{"oscBMix",0.7f},{"sub",0.2f},
            {"cutoff",800},{"res",0.25f},{"fenv",0.4f},
            {"aA",2.2f},{"aD",2.5f},{"aS",0.7f},{"aR",1.05f},
            {"fA",2.5f},{"fD",3.0f},{"fS",0.4f},{"fR",0.875f},
            {"width",0.9f},{"chorus",0.55f},{"delayMix",0.175f},{"delayTime",750},{"delayFb",0.5f},
            {"reverbMix",0.42f},{"reverbSize",0.95f} } },

        { "Crystal Pad", "Pads", {
            {"oscAWave",1},{"oscALevel",0.6f},{"oscBWave",2},{"oscBDetune",10},{"oscBMix",0.4f},
            {"fmLevel",0.5f},{"fmRatio",4},{"fmIndex",0.25f},{"fmDecay",3.0f},{"fmTine",0.2f},
            {"cutoff",3000},{"res",0.1f},{"fenv",0.2f},
            {"aA",1.2f},{"aD",2.0f},{"aS",0.8f},{"aR",0.875f},
            {"fA",1.5f},{"fD",2.0f},{"fS",0.6f},
            {"width",0.8f},{"chorus",0.7f},{"delayMix",0.14f},{"delayTime",600},{"delayFb",0.4f},
            {"reverbMix",0.385f},{"reverbSize",0.9f} } },

        { "Warm Air", "Pads", {
            {"oscAWave",1},{"oscALevel",0.7f},{"oscBWave",1},{"oscBDetune",12},{"oscBMix",0.8f},{"sub",0.1f},
            {"cutoff",1400},{"res",0.05f},{"fenv",0.2f},
            {"aA",1.5f},{"aD",2.0f},{"aS",0.85f},{"aR",0.875f},
            {"lfoRate",0.3f},{"lfoCutoff",0.15f},
            {"width",0.9f},{"chorus",0.6f},{"reverbMix",0.35f},{"reverbSize",0.9f} } },

        // ---------------- LEADS ----------------
        { "Honey Lead", "Leads", {
            // Smooth mono saw through a 24 dB ladder. Settings modelled on a Surge XT factory lead
            // (by Claes). Mod wheel opens the filter; aftertouch does too.
            {"oscAWave",2},{"oscALevel",1},{"oscBMix",0},{"sub",0},{"mono",1},{"glide",0.021f},
            {"ladder",1},{"cutoff",620},{"res",0.47f},{"fenv",0},{"keyTrack",1},
            {"aA",0.004f},{"aD",1.0f},{"aS",1},{"aR",0.016f},
            {"lfoRate",4.7f},{"lfoDelay",0.6f},{"lfoPitch",0.34f},
            {"velAmp",0},{"wheelVib",0},{"wheelCutoff",0.81f},{"atCutoff",0.47f},
            {"width",0},{"drive",0.3f},{"chorus",0},
            {"delayMix",0.399f},{"delayTime",500},{"delayFb",0.71f},{"delayLoCut",195},{"delayHiCut",7100},
            {"reverbMix",0},{"master",-6} } },

        { "Sine Lead", "Leads", {
            {"oscAWave",0},{"oscALevel",1},{"oscBMix",0},{"mono",1},{"glide",0.05f},
            {"cutoff",6000},{"fenv",0},{"keyTrack",0},
            {"aA",0.02f},{"aD",0.5f},{"aS",0.9f},{"aR",0.14f},
            {"lfoRate",5.5f},{"lfoDelay",0.5f},{"lfoPitch",0.25f},
            {"width",0},{"chorus",0.2f},{"delayMix",0.21f},{"delayTime",375},{"delayFb",0.4f},{"reverbMix",0.21f} } },

        { "Triangle Lead", "Leads", {
            {"oscAWave",1},{"oscALevel",1},{"oscBWave",1},{"oscBDetune",6},{"oscBMix",0.35f},{"mono",1},{"glide",0.06f},
            {"cutoff",5000},{"res",0.1f},{"fenv",0.1f},
            {"aA",0.015f},{"aD",0.6f},{"aS",0.85f},{"aR",0.158f},
            {"lfoRate",5.2f},{"lfoDelay",0.4f},{"lfoPitch",0.2f},
            {"width",0},{"chorus",0.3f},{"delayMix",0.196f},{"delayTime",375},{"delayFb",0.45f},{"reverbMix",0.21f} } },

        { "Flute Sine", "Leads", {
            {"oscAWave",0},{"oscALevel",0.9f},{"oscBWave",1},{"oscBMix",0.2f},{"oscBOct",1},{"oscBDetune",0},
            {"mono",1},{"glide",0.03f},{"cutoff",4000},{"fenv",0.05f},
            {"aA",0.08f},{"aD",0.3f},{"aS",0.9f},{"aR",0.105f},
            {"lfoRate",4.8f},{"lfoDelay",0.3f},{"lfoPitch",0.18f},{"lfoCutoff",0.05f},
            {"width",0},{"chorus",0.25f},{"delayMix",0.14f},{"delayTime",500},{"delayFb",0.35f},{"reverbMix",0.28f} } },

        { "Soft Square Lead", "Leads", {
            {"oscAWave",3},{"oscALevel",0.7f},{"oscBWave",1},{"oscBMix",0.5f},{"oscBOct",-1},{"oscBDetune",4},
            {"mono",1},{"glide",0.05f},{"cutoff",2200},{"res",0.15f},{"fenv",0.25f},
            {"aA",0.01f},{"aD",0.6f},{"aS",0.8f},{"aR",0.14f},{"fD",0.4f},{"fS",0.4f},
            {"lfoRate",5.0f},{"lfoDelay",0.5f},{"lfoPitch",0.2f},
            {"width",0},{"chorus",0.3f},{"delayMix",0.175f},{"delayTime",375},{"delayFb",0.4f},{"reverbMix",0.21f} } },

        { "Silk Lead", "Leads", {
            {"oscAWave",2},{"oscALevel",0.7f},{"oscBWave",1},{"oscBDetune",7},{"oscBMix",0.6f},{"mono",1},{"glide",0.06f},
            {"cutoff",3200},{"res",0.2f},{"fenv",0.3f},
            {"aA",0.02f},{"aD",0.5f},{"aS",0.8f},{"aR",0.175f},{"fD",0.4f},{"fS",0.5f},
            {"lfoRate",5.0f},{"lfoDelay",0.6f},{"lfoPitch",0.15f},
            {"width",0},{"drive",0.2f},{"chorus",0.35f},{"delayMix",0.21f},{"delayTime",375},{"delayFb",0.45f},
            {"reverbMix",0.21f},{"reverbSize",0.7f} } },

        { "Whisper Voice", "Leads", {
            {"oscAWave",1},{"oscALevel",0.65f},{"oscBWave",0},{"oscBDetune",5},{"oscBMix",0.7f},
            {"cutoff",1600},{"res",0.35f},{"fenv",0.25f},
            {"aA",0.12f},{"aD",0.8f},{"aS",0.7f},{"aR",0.315f},
            {"fA",0.15f},{"fD",0.8f},{"fS",0.5f},
            {"lfoRate",4.5f},{"lfoDelay",0.4f},{"lfoPitch",0.15f},
            {"chorus",0.5f},{"delayMix",0.21f},{"delayTime",500},{"delayFb",0.5f},
            {"reverbMix",0.35f},{"reverbSize",0.85f} } },

        // ---------------- BASS ----------------
        { "808 Sub Glide", "Bass", {
            {"oscAWave",0},{"oscALevel",1},{"oscBMix",0},{"sub",0},{"mono",1},{"glide",0.08f},
            {"cutoff",900},{"res",0},{"fenv",0},{"keyTrack",0},
            {"aA",0.001f},{"aD",2.4f},{"aS",0.6f},{"aR",0.21f},
            {"width",0},{"drive",0.45f},{"chorus",0},{"reverbMix",0} } },

        { "Sine Bass", "Bass", {
            {"oscAWave",0},{"oscALevel",1},{"oscBWave",1},{"oscBMix",0.2f},{"oscBDetune",0},{"sub",0.3f},
            {"mono",1},{"glide",0.02f},{"cutoff",1200},{"fenv",0},{"keyTrack",0},
            {"aA",0.002f},{"aD",1.0f},{"aS",0.8f},{"aR",0.07f},
            {"width",0},{"drive",0.2f},{"chorus",0},{"reverbMix",0} } },

        { "Dark Sub", "Bass", {
            {"oscAWave",1},{"oscALevel",0.9f},{"oscBWave",0},{"oscBDetune",0},{"oscBMix",0},{"sub",0.6f},
            {"mono",1},{"cutoff",500},{"res",0.1f},{"fenv",0.2f},
            {"aA",0.002f},{"aD",0.8f},{"aS",0.7f},{"aR",0.087f},{"fD",0.3f},{"fS",0.2f},
            {"width",0},{"drive",0.3f},{"chorus",0},{"reverbMix",0} } },

        { "Moody Reese", "Bass", {
            {"oscAWave",2},{"oscALevel",0.6f},{"oscBWave",2},{"oscBDetune",18},{"oscBMix",0.85f},{"sub",0.5f},
            {"mono",1},{"cutoff",420},{"res",0.3f},{"fenv",0.35f},
            {"aA",0.004f},{"aD",0.6f},{"aS",0.8f},{"aR",0.07f},{"fD",0.4f},{"fS",0.3f},
            {"width",0},{"drive",0.5f},{"chorus",0.15f},{"reverbMix",0} } },

        // ---------------- PLUCKS ----------------
        { "Triangle Pluck", "Plucks", {
            {"oscAWave",1},{"oscALevel",1},{"oscBWave",0},{"oscBOct",1},{"oscBMix",0.3f},{"oscBDetune",0},
            {"cutoff",2500},{"fenv",0.5f},{"fA",0.001f},{"fD",0.25f},{"fS",0},
            {"aA",0.001f},{"aD",0.5f},{"aS",0},{"aR",0.14f},
            {"width",0.5f},{"chorus",0.3f},{"delayMix",0.21f},{"delayTime",375},{"delayFb",0.4f},
            {"reverbMix",0.245f},{"reverbSize",0.7f} } },

        { "Glass Pluck", "Plucks", {
            {"oscAWave",2},{"oscALevel",0.8f},{"oscBWave",3},{"oscBDetune",5},{"oscBMix",0.4f},
            {"cutoff",1200},{"res",0.25f},{"fenv",0.7f},
            {"aA",0.001f},{"aD",0.45f},{"aS",0},{"aR",0.122f},
            {"fA",0.001f},{"fD",0.3f},{"fS",0},{"fR",0.105f},
            {"width",0.5f},{"chorus",0.3f},{"delayMix",0.21f},{"delayTime",375},{"delayFb",0.4f},
            {"reverbMix",0.245f},{"reverbSize",0.7f} } },

        { "Dusty Guitar", "Plucks", {
            {"oscAWave",2},{"oscALevel",0.75f},{"oscBWave",1},{"oscBDetune",-4},{"oscBMix",0.5f},
            {"cutoff",1500},{"res",0.15f},{"fenv",0.6f},
            {"aA",0.001f},{"aD",0.7f},{"aS",0.05f},{"aR",0.14f},{"fD",0.25f},{"fS",0},
            {"width",0.4f},{"drive",0.4f},{"chorus",0.4f},{"delayMix",0.14f},{"delayTime",375},{"delayFb",0.35f},
            {"reverbMix",0.21f},{"reverbSize",0.6f} } },

        // ---------------- ARPS ----------------
        // Each one switches the arpeggiator on: hold a chord and it plays the notes one after another, locked to the
        // host's tempo. arpRate: 0 1/4, 1 1/8, 2 1/8T, 3 1/16, 4 1/16T, 5 1/32.
        // arpPattern: 0 Up, 1 Down, 2 Up/Down, 3 Random, 4 As Played, 5 Converge.
        // Hyperpop and rage: bright stacked saws, fast 16ths, a little drive.
        { "Hyper Arp", "Arps", {
            {"oscAWave",2},{"oscALevel",0.9f},{"unison",5},{"uniDetune",0.45f},
            {"oscBWave",3},{"oscBOct",1},{"oscBDetune",10},{"oscBMix",0.25f},{"ladder",1},
            {"cutoff",7000},{"res",0.15f},{"fenv",0.4f},{"keyTrack",0.7f},
            {"aA",0.002f},{"aD",0.2f},{"aS",0},{"aR",0.09f},{"fA",0.002f},{"fD",0.14f},{"fS",0.1f},
            {"width",0.8f},{"drive",0.4f},{"chorus",0.25f},
            {"delayMix",0.18f},{"delayTime",300},{"delayFb",0.35f},{"reverbMix",0.12f},{"reverbSize",0.5f},
            {"arpOn",1},{"arpRate",3},{"arpPattern",0},{"arpOct",2},{"arpGate",0.45f},{"arpSwing",0} } },

        { "Rage Run", "Arps", {
            {"oscAWave",2},{"oscALevel",1},{"unison",3},{"uniDetune",0.35f},
            {"oscBWave",2},{"oscBOct",1},{"oscBDetune",8},{"oscBMix",0.3f},{"ladder",1},
            {"cutoff",5500},{"res",0.2f},{"fenv",0.5f},{"keyTrack",0.6f},
            {"aA",0.002f},{"aD",0.22f},{"aS",0},{"aR",0.07f},{"fA",0.002f},{"fD",0.16f},{"fS",0},
            {"width",0.6f},{"drive",0.55f},{"chorus",0.15f},
            {"delayMix",0.1f},{"delayTime",214},{"delayFb",0.3f},{"reverbMix",0.06f},
            {"arpOn",1},{"arpRate",3},{"arpPattern",2},{"arpOct",2},{"arpGate",0.4f},{"arpSwing",0} } },

        { "Neon Chase", "Arps", {
            {"oscAWave",2},{"oscALevel",0.45f},{"oscBMix",0},{"unison",3},{"uniDetune",0.3f},
            {"fmLevel",0.7f},{"fmRatio",5},{"fmIndex",0.45f},{"fmDecay",0.5f},{"fmTine",0.5f},
            {"cutoff",9500},{"res",0.1f},{"fenv",0.3f},
            {"aA",0.001f},{"aD",0.35f},{"aS",0},{"aR",0.15f},
            {"width",0.8f},{"drive",0.25f},{"chorus",0.3f},
            {"delayMix",0.28f},{"delayTime",321},{"delayFb",0.4f},{"reverbMix",0.2f},{"reverbSize",0.65f},
            {"arpOn",1},{"arpRate",3},{"arpPattern",5},{"arpOct",3},{"arpGate",0.5f},{"arpSwing",0} } },

        // Plugg: soft bells and plucks, dreamy tails, relaxed 8ths and triplets.
        { "Plugg Bells", "Arps", {
            {"oscAWave",0},{"oscALevel",0.45f},{"oscBMix",0},
            {"fmLevel",0.8f},{"fmRatio",6},{"fmIndex",0.4f},{"fmDecay",0.9f},{"fmTine",0.5f},
            {"cutoff",8000},{"res",0},{"fenv",0},{"keyTrack",0.3f},
            {"aA",0.001f},{"aD",0.9f},{"aS",0},{"aR",0.35f},
            {"width",0.8f},{"chorus",0.35f},
            {"delayMix",0.28f},{"delayTime",428},{"delayFb",0.45f},{"delayHiCut",6000},{"reverbMix",0.35f},{"reverbSize",0.75f},
            {"arpOn",1},{"arpRate",1},{"arpPattern",0},{"arpOct",2},{"arpGate",0.55f},{"arpSwing",0.12f} } },

        { "Dream Plugg", "Arps", {
            {"oscAWave",1},{"oscALevel",0.9f},{"oscBWave",0},{"oscBOct",1},{"oscBMix",0.35f},{"oscBDetune",4},
            {"cutoff",3200},{"res",0.1f},{"fenv",0.5f},{"keyTrack",0.4f},
            {"aA",0.002f},{"aD",0.7f},{"aS",0},{"aR",0.3f},{"fA",0.002f},{"fD",0.35f},{"fS",0},
            {"width",0.9f},{"chorus",0.5f},
            {"delayMix",0.3f},{"delayTime",375},{"delayFb",0.5f},{"delayHiCut",5000},{"reverbMix",0.4f},{"reverbSize",0.8f},
            {"arpOn",1},{"arpRate",4},{"arpPattern",4},{"arpOct",2},{"arpGate",0.6f},{"arpSwing",0} } },

        { "Sparkle Pluck", "Arps", {
            {"oscAWave",2},{"oscALevel",0.7f},{"oscBWave",3},{"oscBOct",1},{"oscBDetune",5},{"oscBMix",0.3f},
            {"fmLevel",0.3f},{"fmRatio",8},{"fmIndex",0.3f},{"fmDecay",0.4f},{"fmTine",0.6f},
            {"cutoff",2600},{"res",0.2f},{"fenv",0.7f},{"keyTrack",0.6f},
            {"aA",0.001f},{"aD",0.3f},{"aS",0},{"aR",0.14f},{"fA",0.001f},{"fD",0.22f},{"fS",0},
            {"width",0.7f},{"chorus",0.3f},
            {"delayMix",0.35f},{"delayTime",321},{"delayFb",0.45f},{"delayHiCut",7000},{"reverbMix",0.3f},{"reverbSize",0.7f},
            {"arpOn",1},{"arpRate",3},{"arpPattern",3},{"arpOct",3},{"arpGate",0.35f},{"arpSwing",0} } },

        { "Cloud Arp", "Arps", {
            {"oscAWave",0},{"oscALevel",0.8f},{"oscBWave",1},{"oscBMix",0.5f},{"oscBDetune",6},
            {"cutoff",4200},{"res",0.05f},{"fenv",0.2f},{"keyTrack",0.3f},
            {"aA",0.02f},{"aD",0.9f},{"aS",0.5f},{"aR",0.5f},
            {"width",0.9f},{"chorus",0.5f},
            {"delayMix",0.25f},{"delayTime",428},{"delayFb",0.4f},{"reverbMix",0.5f},{"reverbSize",0.85f},
            {"arpOn",1},{"arpRate",2},{"arpPattern",2},{"arpOct",2},{"arpGate",0.9f},{"arpSwing",0} } },

        // House: plucky saws and stabs with a shuffle.
        { "House Pluck", "Arps", {
            {"oscAWave",2},{"oscALevel",0.8f},{"oscBWave",2},{"oscBDetune",10},{"oscBMix",0.55f},
            {"cutoff",1800},{"res",0.3f},{"fenv",0.75f},{"keyTrack",0.5f},
            {"aA",0.001f},{"aD",0.26f},{"aS",0},{"aR",0.1f},{"fA",0.001f},{"fD",0.22f},{"fS",0},
            {"width",0.5f},{"drive",0.2f},{"chorus",0.2f},
            {"delayMix",0.12f},{"delayTime",375},{"delayFb",0.3f},{"reverbMix",0.1f},
            {"arpOn",1},{"arpRate",3},{"arpPattern",0},{"arpOct",2},{"arpGate",0.5f},{"arpSwing",0.3f} } },

        { "Club Stab Arp", "Arps", {
            {"oscAWave",3},{"oscALevel",0.7f},{"oscBWave",2},{"oscBDetune",7},{"oscBMix",0.6f},{"unison",3},{"uniDetune",0.25f},{"ladder",1},
            {"cutoff",2600},{"res",0.25f},{"fenv",0.6f},{"keyTrack",0.5f},
            {"aA",0.001f},{"aD",0.2f},{"aS",0},{"aR",0.08f},{"fA",0.001f},{"fD",0.17f},{"fS",0.05f},
            {"width",0.7f},{"drive",0.25f},{"chorus",0.25f},
            {"delayMix",0.15f},{"delayTime",375},{"delayFb",0.3f},{"reverbMix",0.12f},
            {"arpOn",1},{"arpRate",1},{"arpPattern",0},{"arpOct",1},{"arpGate",0.35f},{"arpSwing",0.1f} } },

        { "Deep Arp", "Arps", {
            {"oscAWave",1},{"oscALevel",0.9f},{"oscBWave",0},{"oscBMix",0.5f},{"oscBDetune",5},{"sub",0.2f},
            {"cutoff",1600},{"res",0.15f},{"fenv",0.4f},{"keyTrack",0.4f},
            {"aA",0.003f},{"aD",0.4f},{"aS",0.1f},{"aR",0.2f},{"fA",0.003f},{"fD",0.3f},{"fS",0.1f},
            {"width",0.6f},{"chorus",0.5f},
            {"delayMix",0.2f},{"delayTime",375},{"delayFb",0.35f},{"reverbMix",0.3f},{"reverbSize",0.7f},
            {"arpOn",1},{"arpRate",3},{"arpPattern",2},{"arpOct",2},{"arpGate",0.7f},{"arpSwing",0.2f} } },

        // Hyperpop: glitchy, bright, very fast.
        { "Pop Glitch", "Arps", {
            {"oscAWave",3},{"oscALevel",0.8f},{"oscBWave",2},{"oscBOct",1},{"oscBDetune",7},{"oscBMix",0.4f},{"unison",3},{"uniDetune",0.3f},
            {"cutoff",9000},{"res",0.3f},{"fenv",0.35f},{"keyTrack",0.8f},
            {"aA",0.001f},{"aD",0.12f},{"aS",0},{"aR",0.05f},{"fA",0.001f},{"fD",0.1f},{"fS",0.2f},
            {"width",0.9f},{"drive",0.3f},{"chorus",0.2f},
            {"delayMix",0.2f},{"delayTime",214},{"delayFb",0.4f},{"reverbMix",0.1f},
            {"arpOn",1},{"arpRate",5},{"arpPattern",3},{"arpOct",3},{"arpGate",0.3f},{"arpSwing",0} } },

        { "Candy Arp", "Arps", {
            {"oscAWave",0},{"oscALevel",0.6f},{"oscBMix",0},
            {"fmLevel",0.7f},{"fmRatio",5},{"fmIndex",0.35f},{"fmDecay",0.6f},{"fmTine",0.4f},
            {"cutoff",11000},{"res",0},{"fenv",0},{"keyTrack",0.4f},
            {"aA",0.001f},{"aD",0.55f},{"aS",0},{"aR",0.25f},
            {"width",0.8f},{"drive",0.1f},{"chorus",0.4f},
            {"delayMix",0.2f},{"delayTime",300},{"delayFb",0.35f},{"reverbMix",0.25f},{"reverbSize",0.65f},
            {"arpOn",1},{"arpRate",3},{"arpPattern",0},{"arpOct",3},{"arpGate",0.5f},{"arpSwing",0} } },
    };
    static const bool tagged = (applyTags (presets), true);
    (void) tagged;
    return presets;
}

#if LUMEN_TRIAL
// The free trial: two or three sounds from every category. Enough to hear what Lumen is about.
bool inTrial (const juce::String& name)
{
    static const char* const names[] = {
        "Rage Lead", "Rage Bell",                          // Rage
        "Fat Saw Lead", "Warm Pad",                        // Basic
        "Crystal EP", "Tine EP", "Lumen Wurli",            // Keys
        "Crystal Bell", "Music Box",                       // Bells
        "Midnight Haze", "Crystal Pad", "Warm Air",        // Pads
        "Honey Lead", "Silk Lead",                         // Leads
        "808 Sub Glide", "Sine Bass",                      // Bass
        "Glass Pluck", "Triangle Pluck",                   // Plucks
        "Plugg Bells", "House Pluck", "Hyper Arp" };       // Arps
    for (const char* n : names) if (name == n) return true;
    return false;
}
#endif
}

const std::vector<Preset>& getFactoryPresets()
{
   #if LUMEN_TRIAL
    static const std::vector<Preset> trial = [] {
        std::vector<Preset> v;
        for (const auto& p : allPresets()) if (inTrial (p.name)) v.push_back (p);
        return v;
    }();
    return trial;
   #else
    return allPresets();
   #endif
}
}
