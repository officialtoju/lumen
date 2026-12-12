#pragma once
#include "PluginProcessor.h"

inline juce::Font lumenFont (float height, int style = juce::Font::plain)
{
    return juce::Font (juce::FontOptions (height, style));
}

// Colour IDs for the two skins. Components look these up with findColour(), so every plugin
// instance has its own skin (two Lumens in one project can differ).
namespace skin
{
enum ColourIds
{
    bg = 0x2a00001, panel, panelHi, outline, text, caption, textDim,
    accent, accent2, onAccent, knobTop, knobBot, shadow
};
}

class LumenLookAndFeel : public juce::LookAndFeel_V4
{
public:
    LumenLookAndFeel();
    void setSkin (bool dark); // false = white/grey/blue, true = dark
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return lumenFont (13.0f); }
    juce::Font getPopupMenuFont() override { return lumenFont (13.0f); }
};

// Rotary knob with caption, bound to a parameter.
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& s, const juce::String& paramID, const juce::String& caption);
    void resized() override;
    void paint (juce::Graphics&) override;
    void setCompact (juce::Component* popupParent); // no value box; value shows in a popup while dragging
    void lookAndFeelChanged() override;
private:
    juce::Slider slider;
    juce::String caption;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};

// Captioned drop-down bound to a choice parameter.
class ChoiceBox : public juce::Component
{
public:
    ChoiceBox (juce::AudioProcessorValueTreeState& s, const juce::String& paramID, const juce::String& caption);
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    juce::ComboBox box;
    juce::String caption;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

class Panel : public juce::Component
{
public:
    explicit Panel (const juce::String& t) : title (t) {}
    void paint (juce::Graphics&) override;
    void resized() override;
    void addKnob (Knob* k) { knobs.add (k); addAndMakeVisible (k); }
    void addChoice (ChoiceBox* c) { choices.add (c); addAndMakeVisible (c); }
    void setTitleComponent (juce::Component* c) { titleComponent = c; addAndMakeVisible (c); }
private:
    juce::String title;
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<ChoiceBox> choices;
    juce::Component* titleComponent = nullptr;
};

// Key entry, "already on 2 computers" prompt and licence status. Shown over the interface.
class LicensePanel : public juce::Component
{
public:
    explicit LicensePanel (lumen::LicenseManager&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
    std::function<void()> onClose;
private:
    void buy();
    lumen::LicenseManager& license;
    juce::Label title, body, hint;
    juce::TextEditor keyEdit, emailEdit;
    juce::TextButton primary, buy1, buy2, freeBtn, otherKeyBtn, deactivateBtn, closeBtn;
    juce::Rectangle<int> card;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LicensePanel)
};

// The whole interface, always laid out at its design size. LumenEditor scales it to the window.
class LumenView : public juce::Component,
                  private juce::ListBoxModel,
                  private juce::Timer
{
public:
    explicit LumenView (LumenProcessor&);
    ~LumenView() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int designWidth = 1000, designHeight = 640;
    std::function<void (float)> onSizeChosen;
    void setDarkExternal (bool shouldBeDark) { setDark (shouldBeDark, false); }

private:
    // preset browser
    int getNumRows() override { return visiblePresets.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void timerCallback() override;
    void rebuildPresetList();
    void selectPreset (int presetIndex);
    void stepPreset (int delta);

    LumenProcessor& proc;
    LumenLookAndFeel lnf;

    juce::OwnedArray<juce::TextButton> categoryButtons;
    juce::String currentCategory = "All";
    juce::Array<int> visiblePresets;
    juce::ListBox presetList;
    juce::Label presetName;
    juce::TextButton prevButton { "<" }, nextButton { ">" };
    juce::Rectangle<int> browserArea;

    Panel oscPanel { "OSCILLATORS" }, fmPanel { "FM  /  TINE" }, filterPanel { "FILTER" },
          ampPanel { "AMP ENVELOPE" }, fenvPanel { "FILTER ENVELOPE" }, lfoPanel { "LFO  /  VIBRATO" },
          motionPanel { "MOTION" }, performPanel { "PERFORMANCE" }, fxPanel { "EFFECTS" };

    juce::ToggleButton monoButton { "MONO" }, ladderButton { "LADDER" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monoAtt, ladderAtt;
    std::unique_ptr<Knob> masterKnob;
    juce::ComboBox sizeBox;
    juce::ToggleButton skinButton { "DARK" };
    juce::TextButton licenseButton { "LICENSE" };
    std::unique_ptr<LicensePanel> licensePanel;
    int lastLicenseRevision = -1;
    void setDark (bool dark, bool remember);
    void applySkin();

    juce::MidiKeyboardComponent keyboard;
    int lastPresetCounter = -1;
    bool dark = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LumenView)
};

class LumenEditor : public juce::AudioProcessorEditor
{
public:
    explicit LumenEditor (LumenProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void setDark (bool shouldBeDark) { view.setDarkExternal (shouldBeDark); }

    // Default is 78%: about 780 x 500, similar to AIR Xpand!2.
    static constexpr float defaultScale = 0.78f, minScale = 0.6f, maxScale = 1.5f;

private:
    void applyScale (float scale);
    LumenProcessor& proc;
    LumenView view;
    bool ready = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LumenEditor)
};
