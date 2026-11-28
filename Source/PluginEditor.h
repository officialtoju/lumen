#pragma once
#include "PluginProcessor.h"

inline juce::Font velvetFont (float height, int style = juce::Font::plain)
{
    return juce::Font (juce::FontOptions (height, style));
}

class VelvetLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VelvetLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return velvetFont (13.0f); }
    juce::Font getPopupMenuFont() override { return velvetFont (13.0f); }
};

// Rotary knob with caption, bound to a parameter.
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& s, const juce::String& paramID, const juce::String& caption);
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    juce::Slider slider;
    juce::String caption;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};

class Panel : public juce::Component
{
public:
    explicit Panel (const juce::String& t) : title (t) {}
    void paint (juce::Graphics&) override;
    void resized() override;
    void addKnob (Knob* k) { knobs.add (k); addAndMakeVisible (k); }
    juce::Rectangle<int> content() const { return getLocalBounds().reduced (10).withTrimmedTop (24); }
    juce::Array<juce::Component*> extraLeft; // components laid out before the knobs
    int extraWidth = 110;
private:
    juce::String title;
    juce::OwnedArray<Knob> knobs;
};

class VelvetEditor : public juce::AudioProcessorEditor,
                     private juce::ListBoxModel,
                     private juce::Timer
{
public:
    explicit VelvetEditor (VelvetProcessor&);
    ~VelvetEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // preset browser
    int getNumRows() override { return visiblePresets.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void timerCallback() override;
    void rebuildPresetList();
    void selectPreset (int presetIndex);
    void stepPreset (int delta);

    VelvetProcessor& proc;
    VelvetLookAndFeel lnf;

    juce::OwnedArray<juce::TextButton> categoryButtons;
    juce::String currentCategory = "All";
    juce::Array<int> visiblePresets;
    juce::ListBox presetList;
    juce::Label presetName;
    juce::TextButton prevButton { "<" }, nextButton { ">" };

    Panel oscPanel { "OSCILLATORS" }, filterPanel { "FILTER" }, ampPanel { "AMP ENVELOPE" },
          fenvPanel { "FILTER ENVELOPE" }, lfoPanel { "LFO" }, fxPanel { "EFFECTS" };

    juce::ComboBox waveA, waveB;
    juce::Label waveALabel, waveBLabel;
    juce::ToggleButton monoButton { "MONO" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveAAtt, waveBAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monoAtt;
    std::unique_ptr<Knob> masterKnob;

    juce::MidiKeyboardComponent keyboard;
    int lastPresetCounter = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VelvetEditor)
};
