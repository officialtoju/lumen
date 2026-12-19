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

// Glow colour choices for the third skin (the order of the header drop-down). Off = plain dark skin.
enum GlowMode { GlowMulti = 0, GlowCyan, GlowPink, GlowAmber, GlowEmerald, GlowPurple, GlowCrimson,
                GlowBlue, GlowLime, GlowGold, GlowIce, GlowOff, numGlowModes };
inline const char* glowNames[numGlowModes] = { "Multi (Anime)", "Cyan", "Pink", "Amber", "Emerald", "Purple",
                                               "Crimson Red", "Electric Blue", "Lime", "Gold", "Ice White", "Off" };
inline const char* glowShortNames[numGlowModes] = { "MULTI", "CYAN", "PINK", "AMBER", "EMERALD", "PURPLE",
                                                    "RED", "BLUE", "LIME", "GOLD", "ICE", "OFF" };
// Section ids used to colour each part of the interface in "Multi" mode.
enum Section { SecOsc = 0, SecFm, SecFilter, SecAmp, SecFenv, SecLfo, SecMotion, SecPerform, SecFx, SecArp, SecOther };
}

class LumenLookAndFeel : public juce::LookAndFeel_V4
{
public:
    LumenLookAndFeel();
    // dark = false: white/grey/blue. dark = true: dark. dark with a glow mode other than Off: the ambient glow skin.
    void setSkin (bool dark, int glowMode = skin::GlowOff);
    bool glowActive() const noexcept { return darkMode && glow != skin::GlowOff; }
    int getGlowMode() const noexcept { return glow; }
    juce::Colour glowFor (int section, int index) const; // colour for a part of the interface
    static juce::Colour rainbow (float position01);       // red ... violet, for the keyboard
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return lumenFont (13.0f); }
    juce::Font getPopupMenuFont() override { return lumenFont (13.0f); }
    juce::Label* createSliderTextBox (juce::Slider& s) override
    {
        auto* label = LookAndFeel_V4::createSliderTextBox (s);
        label->setFont (lumenFont (12.5f));   // slightly smaller values so they fit under narrow knobs
        return label;
    }
    juce::Font getTextButtonFont (juce::TextButton& b, int height) override
    {
        return b.getProperties().contains ("small") ? lumenFont (11.0f, juce::Font::bold) : LookAndFeel_V4::getTextButtonFont (b, height);
    }
private:
    bool darkMode = false;
    int glow = skin::GlowOff;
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
    void setSection (int sectionId, int indexInSection);
    juce::Point<float> dialCentre();   // centre of the dial, in this component's parent's coordinates
    float dialRadius();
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
    explicit Panel (const juce::String& t, int sectionId = skin::SecOther) : title (t), section (sectionId) {}
    void paint (juce::Graphics&) override;
    void resized() override;
    void addKnob (Knob* k) { k->setSection (section, knobs.size()); knobs.add (k); addAndMakeVisible (k); }
    void addChoice (ChoiceBox* c) { choices.add (c); addAndMakeVisible (c); }
    void setTitleComponent (juce::Component* c) { titleComponent = c; addAndMakeVisible (c); }
private:
    juce::String title;
    int section;
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<ChoiceBox> choices;
    juce::Component* titleComponent = nullptr;
};

// Draws the LED glow on top of the piano keys (the glow skin): a coloured bar at the foot of every key, and a
// bloom on keys that are held. It doesn't take mouse clicks; the keyboard underneath handles those.
class KeyLedOverlay : public juce::Component, private juce::MidiKeyboardStateListener, private juce::AsyncUpdater
{
public:
    KeyLedOverlay (juce::MidiKeyboardComponent&, juce::MidiKeyboardState&);
    ~KeyLedOverlay() override;
    void paint (juce::Graphics&) override;
    std::function<juce::Colour (int)> ledFor; // colour of a key's LED
private:
    void handleNoteOn (juce::MidiKeyboardState*, int, int, float) override { triggerAsyncUpdate(); }
    void handleNoteOff (juce::MidiKeyboardState*, int, int, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { repaint(); }
    juce::MidiKeyboardComponent& keys;
    juce::MidiKeyboardState& state;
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
    void buildCategoryButtons();
    void selectPreset (int presetIndex);
    void stepPreset (int delta);

    LumenProcessor& proc;
    LumenLookAndFeel lnf;

    juce::OwnedArray<juce::TextButton> categoryButtons;
    juce::String currentCategory = "All";
    bool byUse = true;   // browser filters: by what a sound is for (Hook, Intro...) or by its type (Rage, Keys...)
    juce::TextButton sortButton { "BY USE" }, randomButton { "RANDOM" };
    juce::Array<int> visiblePresets;
    juce::ListBox presetList;
    juce::Label presetName;
    juce::TextButton prevButton { "<" }, nextButton { ">" };
    juce::Rectangle<int> browserArea;

    Panel oscPanel { "OSCILLATORS", skin::SecOsc }, fmPanel { "FM  /  TINE", skin::SecFm },
          filterPanel { "FILTER", skin::SecFilter }, ampPanel { "AMP ENVELOPE", skin::SecAmp },
          fenvPanel { "FILTER ENVELOPE", skin::SecFenv }, lfoPanel { "LFO  /  VIBRATO", skin::SecLfo },
          motionPanel { "MOTION", skin::SecMotion }, performPanel { "PERFORMANCE", skin::SecPerform },
          fxPanel { "EFFECTS", skin::SecFx }, arpPanel { "ARPEGGIATOR", skin::SecArp };

    juce::ToggleButton monoButton { "MONO" }, ladderButton { "LADDER" }, arpButton { "ON" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monoAtt, ladderAtt, arpAtt;
    std::unique_ptr<Knob> masterKnob;
    juce::ComboBox sizeBox;
    juce::ToggleButton skinButton { "DARK" };
    juce::TextButton licenseButton { "LICENSE" };
    juce::TextButton buyButton { "BUY LUMEN" };   // free trial only
    juce::TextButton glowButton { "GLOW: OFF" };
    std::unique_ptr<KeyLedOverlay> keyLeds;
    int glow = skin::GlowOff;
    void setGlow (int mode, bool remember);
    void showGlowMenu();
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
