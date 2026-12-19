#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "SynthEngine.h"
#include "Arpeggiator.h"
#include "Presets.h"
#include "License.h"

// Build options (set by CMake). Licensing is OFF unless the build turns it on.
#ifndef LUMEN_LICENSING
 #define LUMEN_LICENSING 0
#endif
#ifndef LUMEN_LICENSE_URL
 #define LUMEN_LICENSE_URL ""
#endif
// LUMEN_TRIAL = 1: the free trial build (a small set of presets, its own plugin identity, a "get the full version" button).
#ifndef LUMEN_TRIAL
 #define LUMEN_TRIAL 0
#endif
#if LUMEN_TRIAL
 #define LUMEN_NAME "Lumen Trial"
#else
 #define LUMEN_NAME "Lumen"
#endif
#ifndef LUMEN_VERSION
 #define LUMEN_VERSION "1.0"
#endif
#ifndef LUMEN_PURCHASE_URL
 #define LUMEN_PURCHASE_URL "https://buy.stripe.com/00weVecaK02fdpM41q6Ri03"
#endif

class LumenProcessor : public juce::AudioProcessor
{
public:
    LumenProcessor();
    ~LumenProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return LUMEN_NAME; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    // Factory presets live in Lumen's own browser. They are NOT exposed as host "programs": hosts such as
    // FL Studio name the channel after the current program, so the channel would say "Rage Lead" instead of
    // "Lumen". The host sees a single program called "Lumen".
    int getNumPresets();
    int getCurrentPreset() const { return currentPreset; }
    void loadPreset (int index);
    juce::String getPresetName (int index) const;
    // The name shown in the header: the preset's name, or "Random: Pluck" after the dice button.
    juce::String getDisplayName() const;
    // Builds a new sound from random settings that stay musical (a random lead, pluck, pad, bell, keys or stab).
    // It changes the sound only: master volume, arpeggiator settings, window size and skin stay as they are.
    void randomizeSound();
    void randomizeSound (juce::Random&);

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return LUMEN_NAME; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    std::atomic<int> presetChangeCounter { 0 };
    std::atomic<float> uiScale { 0.78f }; // editor size, saved with the project
    std::atomic<bool> darkSkin { false }; // saved with the project
    lumen::LicenseManager& getLicense() { return license; }
    // tests can change the licence settings (fake server, temp folder) before a processor is created
    static inline std::function<void (lumen::LicenseManager::Options&)> licenseOptionsHook;
    std::atomic<int> glowMode { 11 };       // ambient glow colour (11 = off), saved with the project
    static bool loadDefaultSkin();
    static int loadDefaultGlow();
    static void saveDefaultGlow (int mode);         // last skin the user picked (any project)
    static void saveDefaultSkin (bool dark);

private:
    struct FxParams
    {
        float drive, chorus, tremDepth, tremRate, delayMix, delayTime, delayFb, delayLoCut, delayHiCut, reverbMix, reverbSize, masterDb;
    };

    float pv (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    lumen::VoiceParams readParams() const;
    FxParams readFx() const;
    void processFx (float* l, float* r, int n, const FxParams& fx);
    void clearTails();
    void applyDemoLimit (juce::AudioBuffer<float>&);
    void runArp (juce::MidiBuffer&, const lumen::Arpeggiator::Settings&, double bpm, double ppq, bool hostPlaying, int numSamples);
    static lumen::LicenseManager::Options makeLicenseOptions();

    lumen::SynthEngine engine;
    lumen::Arpeggiator arp;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> work, delayBuffer;
    int delayWrite = 0;
    float delayTimeSmoothed = 375.0f, tremPhase = 0.0f;
    float dlyLp[2] {}, dlyHp[2] {};
    juce::SmoothedValue<float> masterGain, demoGain;
    bool licenseStarted = false;
    lumen::LicenseManager license;
    double sr = 44100.0;
    int currentPreset = 0;
    int randomCount = 0;
    juce::String randomName;   // set after randomizeSound(), cleared when a preset is loaded

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LumenProcessor)
};
