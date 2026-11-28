#include "Presets.h"

// Wave: 0 sine, 1 triangle, 2 saw, 3 square
// Times are in seconds, detune in cents, everything else 0..1 (cutoff in Hz, fenv -1..1).
namespace velvet
{
const std::vector<Preset>& getFactoryPresets()
{
    static const std::vector<Preset> presets =
    {
        // ---------------- KEYS ----------------
        { "Late Night Rhodes", "Keys", {
            {"oscAWave",1},{"oscBWave",0},{"oscBDetune",6},{"oscBMix",0.5f},{"sub",0.0f},
            {"cutoff",2600},{"res",0.12f},{"fenv",0.35f},
            {"aA",0.004f},{"aD",1.6f},{"aS",0.25f},{"aR",0.6f},
            {"fA",0.002f},{"fD",0.7f},{"fS",0.1f},{"fR",0.4f},
            {"drive",0.2f},{"chorus",0.45f},{"delayMix",0.12f},{"delayTime",375},{"delayFb",0.3f},
            {"reverbMix",0.3f},{"reverbSize",0.6f} } },

        { "Toronto Keys", "Keys", {
            {"oscAWave",0},{"oscBWave",1},{"oscBDetune",-8},{"oscBMix",0.6f},{"sub",0.1f},
            {"cutoff",1800},{"res",0.08f},{"fenv",0.45f},
            {"aA",0.003f},{"aD",1.2f},{"aS",0.15f},{"aR",0.5f},
            {"fD",0.5f},{"fS",0.05f},
            {"drive",0.15f},{"chorus",0.3f},{"delayMix",0.2f},{"delayTime",500},{"delayFb",0.4f},
            {"reverbMix",0.4f},{"reverbSize",0.75f} } },

        { "Velvet Wurli", "Keys", {
            {"oscAWave",3},{"oscBWave",1},{"oscBDetune",4},{"oscBMix",0.4f},
            {"cutoff",1400},{"res",0.2f},{"fenv",0.5f},
            {"aA",0.003f},{"aD",0.9f},{"aS",0.2f},{"aR",0.35f},
            {"fD",0.35f},{"fS",0.1f},
            {"drive",0.35f},{"chorus",0.25f},{"reverbMix",0.2f},{"reverbSize",0.5f} } },

        // ---------------- PADS ----------------
        { "Midnight Haze", "Pads", {
            {"oscAWave",2},{"oscBWave",2},{"oscBDetune",14},{"oscBMix",0.9f},{"sub",0.15f},
            {"cutoff",1100},{"res",0.15f},{"fenv",0.3f},
            {"aA",1.4f},{"aD",2.0f},{"aS",0.8f},{"aR",2.4f},
            {"fA",1.8f},{"fD",2.5f},{"fS",0.5f},{"fR",2.0f},
            {"drive",0.1f},{"chorus",0.7f},{"delayMix",0.15f},{"delayTime",600},{"delayFb",0.4f},
            {"reverbMix",0.5f},{"reverbSize",0.9f} } },

        { "OVO Strings", "Pads", {
            {"oscAWave",2},{"oscBWave",3},{"oscBDetune",9},{"oscBMix",0.5f},
            {"cutoff",2200},{"res",0.1f},{"fenv",0.2f},
            {"aA",0.9f},{"aD",1.0f},{"aS",0.85f},{"aR",1.6f},
            {"fA",1.0f},{"fD",1.5f},{"fS",0.6f},
            {"chorus",0.6f},{"reverbMix",0.45f},{"reverbSize",0.85f} } },

        { "Cold Shoulder", "Pads", {
            {"oscAWave",1},{"oscBWave",2},{"oscBDetune",-12},{"oscBMix",0.7f},{"sub",0.2f},
            {"cutoff",800},{"res",0.25f},{"fenv",0.4f},
            {"aA",2.2f},{"aD",2.5f},{"aS",0.7f},{"aR",3.0f},
            {"fA",2.5f},{"fD",3.0f},{"fS",0.4f},{"fR",2.5f},
            {"chorus",0.55f},{"delayMix",0.25f},{"delayTime",750},{"delayFb",0.5f},
            {"reverbMix",0.6f},{"reverbSize",0.95f} } },

        // ---------------- BASS ----------------
        { "808 Sub Glide", "Bass", {
            {"oscAWave",0},{"oscBWave",0},{"oscBMix",0.0f},{"sub",0.0f},{"glide",0.08f},
            {"cutoff",900},{"res",0.0f},{"fenv",0.0f},
            {"aA",0.001f},{"aD",2.4f},{"aS",0.6f},{"aR",0.6f},
            {"drive",0.45f},{"reverbMix",0.0f} } },

        { "Dark Sub", "Bass", {
            {"oscAWave",1},{"oscBWave",0},{"oscBDetune",0},{"oscBMix",0.0f},{"sub",0.6f},
            {"cutoff",500},{"res",0.1f},{"fenv",0.2f},
            {"aA",0.002f},{"aD",0.8f},{"aS",0.7f},{"aR",0.25f},
            {"fD",0.3f},{"fS",0.2f},
            {"drive",0.3f},{"reverbMix",0.0f} } },

        { "Moody Reese", "Bass", {
            {"oscAWave",2},{"oscBWave",2},{"oscBDetune",18},{"oscBMix",0.85f},{"sub",0.5f},
            {"cutoff",420},{"res",0.3f},{"fenv",0.35f},
            {"aA",0.004f},{"aD",0.6f},{"aS",0.8f},{"aR",0.2f},
            {"fD",0.4f},{"fS",0.3f},
            {"drive",0.5f},{"chorus",0.15f} } },

        // ---------------- LEADS ----------------
        { "Silk Lead", "Leads", {
            {"oscAWave",2},{"oscBWave",1},{"oscBDetune",7},{"oscBMix",0.6f},{"glide",0.06f},
            {"cutoff",3200},{"res",0.2f},{"fenv",0.3f},
            {"aA",0.02f},{"aD",0.5f},{"aS",0.8f},{"aR",0.5f},
            {"fD",0.4f},{"fS",0.5f},
            {"drive",0.2f},{"chorus",0.35f},{"delayMix",0.3f},{"delayTime",375},{"delayFb",0.45f},
            {"reverbMix",0.3f},{"reverbSize",0.7f} } },

        { "Whisper Voice", "Leads", {
            {"oscAWave",1},{"oscBWave",0},{"oscBDetune",5},{"oscBMix",0.7f},
            {"cutoff",1600},{"res",0.35f},{"fenv",0.25f},
            {"aA",0.12f},{"aD",0.8f},{"aS",0.7f},{"aR",0.9f},
            {"fA",0.15f},{"fD",0.8f},{"fS",0.5f},
            {"chorus",0.5f},{"delayMix",0.3f},{"delayTime",500},{"delayFb",0.5f},
            {"reverbMix",0.5f},{"reverbSize",0.85f} } },

        // ---------------- PLUCKS ----------------
        { "Glass Pluck", "Plucks", {
            {"oscAWave",2},{"oscBWave",3},{"oscBDetune",5},{"oscBMix",0.4f},
            {"cutoff",1200},{"res",0.25f},{"fenv",0.7f},
            {"aA",0.001f},{"aD",0.45f},{"aS",0.0f},{"aR",0.35f},
            {"fA",0.001f},{"fD",0.3f},{"fS",0.0f},{"fR",0.3f},
            {"chorus",0.3f},{"delayMix",0.3f},{"delayTime",375},{"delayFb",0.4f},
            {"reverbMix",0.35f},{"reverbSize",0.7f} } },

        { "Pluck Bells", "Plucks", {
            {"oscAWave",0},{"oscBWave",0},{"oscBDetune",12},{"oscBMix",0.5f},
            {"cutoff",5000},{"res",0.05f},{"fenv",0.2f},
            {"aA",0.001f},{"aD",1.0f},{"aS",0.0f},{"aR",1.0f},
            {"chorus",0.2f},{"delayMix",0.25f},{"delayTime",500},{"delayFb",0.45f},
            {"reverbMix",0.5f},{"reverbSize",0.8f} } },

        { "Dusty Guitar", "Plucks", {
            {"oscAWave",2},{"oscBWave",1},{"oscBDetune",-4},{"oscBMix",0.5f},
            {"cutoff",1500},{"res",0.15f},{"fenv",0.6f},
            {"aA",0.001f},{"aD",0.7f},{"aS",0.05f},{"aR",0.4f},
            {"fD",0.25f},{"fS",0.0f},
            {"drive",0.4f},{"chorus",0.4f},{"delayMix",0.2f},{"delayTime",375},{"delayFb",0.35f},
            {"reverbMix",0.3f},{"reverbSize",0.6f} } },
    };
    return presets;
}
}
