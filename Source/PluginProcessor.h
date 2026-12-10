#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "SynthEngine.h"
#include "Presets.h"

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

    const juce::String getName() const override { return "Lumen"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    // Factory presets are exposed as host "programs" so every DAW can browse them.
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    std::atomic<int> presetChangeCounter { 0 };
    std::atomic<float> uiScale { 0.78f }; // editor size, saved with the project
    std::atomic<bool> darkSkin { false }; // saved with the project
    static bool loadDefaultSkin();         // last skin the user picked (any project)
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

    lumen::SynthEngine engine;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> work, delayBuffer;
    int delayWrite = 0;
    float delayTimeSmoothed = 375.0f, tremPhase = 0.0f;
    float dlyLp[2] {}, dlyHp[2] {};
    juce::SmoothedValue<float> masterGain;
    double sr = 44100.0;
    int currentPreset = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LumenProcessor)
};
