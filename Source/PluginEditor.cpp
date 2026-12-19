#include "PluginEditor.h"

namespace
{
struct Palette
{
    juce::uint32 bg, panel, panelHi, outline, text, caption, textDim, accent, accent2, onAccent, knobTop, knobBot, shadow;
};

// Light: white / grey / blue, blue lettering.
constexpr Palette lightPalette { 0xffeef1f6, 0xffffffff, 0xfff3f5f9, 0xffd5dbe5, 0xff1d4ed8, 0xff3b6fe6, 0xff8792a6,
                                 0xff2563eb, 0xff93c5fd, 0xffffffff, 0xffffffff, 0xffdde3ec, 0x1a1e293b };
// Dark: deep navy-charcoal panels, soft blue lettering.
constexpr Palette darkPalette  { 0xff0d1017, 0xff161b25, 0xff202736, 0xff2b3446, 0xff9dbfff, 0xff6f9cf0, 0xff7b879c,
                                 0xff4f8cff, 0xff23418f, 0xffffffff, 0xff303a4f, 0xff181e2b, 0x66000000 };
// Glow: near-black brushed-metal panels. Text stays the same crisp soft blue as the dark skin.
// accent and accent2 are replaced by the chosen glow colour; onAccent is dark so it reads on bright glow colours.
constexpr Palette glowPalette  { 0xff07080c, 0xff12151d, 0xff1b2030, 0xff2c3346, 0xff9dbfff, 0xff6f9cf0, 0xff7b879c,
                                 0xff4f8cff, 0xff23418f, 0xff0b0d12, 0xff3a4152, 0xff12151c, 0x99000000 };
}

//==============================================================================
LumenLookAndFeel::LumenLookAndFeel() { setSkin (false, skin::GlowOff); }

juce::Colour LumenLookAndFeel::rainbow (float t)
{
    return juce::Colour::fromHSV (juce::jlimit (0.0f, 1.0f, t) * 0.83f, 0.78f, 1.0f, 1.0f); // red through violet
}

juce::Colour LumenLookAndFeel::glowFor (int section, int index) const
{
    using namespace skin;
    static const juce::uint32 single[numGlowModes] = {
        0, 0xff06B6D4, 0xffEC4899, 0xffF59E0B, 0xff10B981, 0xff8B5CF6, 0xffEF4444, 0xff3B82F6, 0xff84CC16, 0xffEAB308, 0xffE2E8F0, 0 };
    if (glow > GlowMulti && glow < GlowOff) return juce::Colour (single[glow]);

    // Multi (Anime): every part of the interface gets its own colour
    const juce::Colour purple (0xffA855F7), cyan (0xff22D3EE), pink (0xffEC4899), magenta (0xffD946EF),
                       emerald (0xff10B981), amber (0xffF59E0B), aqua (0xff06B6D4);
    switch (section)
    {
        case SecOsc:     return index % 2 == 0 ? purple : cyan;
        case SecFm:      return pink;
        case SecFilter:  return emerald;
        case SecAmp:
        case SecFenv:    return amber;
        case SecLfo:
        case SecMotion:
        case SecPerform: return aqua;
        case SecFx:      return index % 2 == 0 ? pink : magenta;
        case SecArp:     return juce::Colour (0xffA3E635);
        default:         return purple;
    }
}

void LumenLookAndFeel::setSkin (bool dark, int glowMode)
{
    darkMode = dark;
    glow = glowMode;
    const auto& c = glowActive() ? glowPalette : dark ? darkPalette : lightPalette;
    juce::Colour accent (c.accent), accent2 (c.accent2);
    if (glowActive())
    {
        accent = glowFor (skin::SecOther, 0);          // main glow colour: pink-purple for Multi, or the single colour
        if (glow == skin::GlowMulti) accent = juce::Colour (0xffEC4899);
        accent2 = accent.darker (0.6f);
    }
    const juce::Colour bg (c.bg), panel (c.panel), panelHi (c.panelHi), outline (c.outline), text (c.text),
                       onAccent (c.onAccent);

    setColour (skin::bg, bg);               setColour (skin::panel, panel);
    setColour (skin::panelHi, panelHi);     setColour (skin::outline, outline);
    setColour (skin::text, text);           setColour (skin::caption, juce::Colour (c.caption));
    setColour (skin::textDim, juce::Colour (c.textDim));
    setColour (skin::accent, accent);       setColour (skin::accent2, accent2);
    setColour (skin::onAccent, onAccent);   setColour (skin::knobTop, juce::Colour (c.knobTop));
    setColour (skin::knobBot, juce::Colour (c.knobBot));
    setColour (skin::shadow, juce::Colour (c.shadow));

    setColour (juce::ResizableWindow::backgroundColourId, bg);
    setColour (juce::ComboBox::backgroundColourId, panelHi);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::outlineColourId, outline);
    setColour (juce::ComboBox::arrowColourId, accent);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent);
    setColour (juce::PopupMenu::highlightedTextColourId, onAccent);
    setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::TextButton::buttonColourId, panelHi);
    setColour (juce::TextButton::buttonOnColourId, accent);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, onAccent);
    setColour (juce::CaretComponent::caretColourId, accent);
    setColour (juce::TextEditor::highlightColourId, accent2);
    setColour (juce::TextEditor::highlightedTextColourId, text);
    setColour (juce::Label::textColourId, text);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::ScrollBar::thumbColourId, outline);
    setColour (juce::TextEditor::backgroundColourId, panelHi);
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::outlineColourId, outline);
    setColour (juce::TextEditor::focusedOutlineColourId, accent);
}

void LumenLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, juce::Slider& s)
{
    const auto bg = findColour (skin::bg); juce::ignoreUnused (bg);
    const auto panelHi = findColour (skin::panelHi), outline = findColour (skin::outline),
               text = findColour (skin::text), accent = findColour (skin::accent),
               accent2 = findColour (skin::accent2), onAccent = findColour (skin::onAccent),
               knobTop = findColour (skin::knobTop), knobBot = findColour (skin::knobBot);
    juce::ignoreUnused (panelHi, outline, text, accent, accent2, onAccent, knobTop, knobBot);
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float track = 3.0f;

    if (glowActive())
    {
        // Ambient glow skin: a bright coloured ring with bloom around a brushed-metal knob.
        const auto col = glowFor ((int) s.getProperties().getWithDefault ("sec", skin::SecOther),
                                  (int) s.getProperties().getWithDefault ("idx", 0));
        const bool bip = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
        const float from0 = bip ? (startAngle + endAngle) * 0.5f : startAngle;

        juce::Path track0;
        track0.addCentredArc (c.x, c.y, radius - track, radius - track, 0.0f, startAngle, endAngle, true);
        g.setColour (outline.withAlpha (0.9f));
        g.strokePath (track0, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path val;
        val.addCentredArc (c.x, c.y, radius - track, radius - track, 0.0f, juce::jmin (from0, angle), juce::jmax (from0, angle), true);
        g.setColour (col.withAlpha (0.22f));
        g.strokePath (val, juce::PathStrokeType (track + 6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (col.withAlpha (0.45f));
        g.strokePath (val, juce::PathStrokeType (track + 2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (col.brighter (0.25f));
        g.strokePath (val, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float br = radius - track * 3.2f;
        g.setColour (findColour (skin::shadow));
        g.fillEllipse (c.x - br, c.y - br + 2.5f, br * 2.0f, br * 2.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6b7388), c.x - br * 0.4f, c.y - br * 0.5f,
                                                 juce::Colour (0xff0f1219), c.x + br * 0.75f, c.y + br * 0.85f, true));
        g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.35f), c.x, c.y - br,
                                                 juce::Colours::black.withAlpha (0.6f), c.x, c.y + br, false));
        g.drawEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f, 1.4f);
        g.setColour (col.withAlpha (0.18f));   // coloured light reflected on the metal
        g.fillEllipse (c.x - br * 0.8f, c.y - br * 0.8f, br * 1.6f, br * 1.6f);

        juce::Path pt;
        pt.addRoundedRectangle (-1.5f, -br + 3.0f, 3.0f, br * 0.5f, 1.2f);
        const auto xf = juce::AffineTransform::rotation (angle).translated (c.x, c.y);
        g.setColour (col.withAlpha (0.35f));
        g.strokePath (pt, juce::PathStrokeType (3.0f), xf);
        g.setColour (col.brighter (0.4f));
        g.fillPath (pt, xf);
        return;
    }

    juce::Path bgArc;
    bgArc.addCentredArc (c.x, c.y, radius - track, radius - track, 0.0f, startAngle, endAngle, true);
    g.setColour (outline);
    g.strokePath (bgArc, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // value arc (bipolar params start from the centre)
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    juce::Path valArc;
    valArc.addCentredArc (c.x, c.y, radius - track, radius - track, 0.0f,
                          juce::jmin (from, angle), juce::jmax (from, angle), true);
    g.setGradientFill (juce::ColourGradient (accent2, c.x - radius, c.y, accent, c.x + radius, c.y, false));
    g.strokePath (valArc, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float bodyR = radius - track * 3.2f;
    // soft drop shadow, then a light grey knob body
    g.setColour (findColour (skin::shadow));
    g.fillEllipse (c.x - bodyR, c.y - bodyR + 2.0f, bodyR * 2.0f, bodyR * 2.0f);
    g.setGradientFill (juce::ColourGradient (knobTop, c.x, c.y - bodyR, knobBot, c.x, c.y + bodyR, false));
    g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour (outline);
    g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

    juce::Path ptr;
    ptr.addRoundedRectangle (-1.25f, -bodyR + 3.0f, 2.5f, bodyR * 0.45f, 1.0f);
    g.setColour (accent);
    g.fillPath (ptr, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

void LumenLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto bg = findColour (skin::bg); juce::ignoreUnused (bg);
    const auto panelHi = findColour (skin::panelHi), outline = findColour (skin::outline),
               text = findColour (skin::text), accent = findColour (skin::accent),
               accent2 = findColour (skin::accent2), onAccent = findColour (skin::onAccent),
               knobTop = findColour (skin::knobTop), knobBot = findColour (skin::knobBot);
    juce::ignoreUnused (panelHi, outline, text, accent, accent2, onAccent, knobTop, knobBot);
    auto r = juce::Rectangle<int> (0, 0, w, h).toFloat().reduced (0.5f);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (outline);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    juce::Path arrow;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (accent);
    g.fillPath (arrow);
}

void LumenLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    const auto bg = findColour (skin::bg); juce::ignoreUnused (bg);
    const auto panelHi = findColour (skin::panelHi), outline = findColour (skin::outline),
               text = findColour (skin::text), accent = findColour (skin::accent),
               accent2 = findColour (skin::accent2), onAccent = findColour (skin::onAccent),
               knobTop = findColour (skin::knobTop), knobBot = findColour (skin::knobBot);
    juce::ignoreUnused (panelHi, outline, text, accent, accent2, onAccent, knobTop, knobBot);
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    if (glowActive())
    {
        const auto col = glowFor ((int) b.getProperties().getWithDefault ("sec", skin::SecOther), 0);
        if (on)
        {
            for (int i = 3; i >= 1; --i)   // bloom
            {
                g.setColour (col.withAlpha (0.10f * (4 - i)));
                g.fillRoundedRectangle (r.expanded ((float) i), 5.0f + (float) i);
            }
            g.setGradientFill (juce::ColourGradient (col.brighter (0.2f), 0.0f, r.getY(), col.darker (0.25f), 0.0f, r.getBottom(), false));
        }
        else g.setColour (panelHi.brighter (highlighted ? 0.1f : 0.0f));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (on ? col.brighter (0.4f) : col.withAlpha (0.55f));
        g.drawRoundedRectangle (r, 5.0f, 1.2f);
        g.setColour (on ? onAccent : text);
        g.setFont (lumenFont (11.0f, juce::Font::bold));
        g.drawText (b.getButtonText(), r, juce::Justification::centred);
        return;
    }
    g.setColour (on ? accent : panelHi.darker (highlighted ? 0.04f : 0.0f));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (on ? accent : outline);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    g.setColour (on ? onAccent : text);
    g.setFont (lumenFont (11.0f, juce::Font::bold));
    g.drawText (b.getButtonText(), r, juce::Justification::centred);
}

void LumenLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& base,
                                             bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    if (glowActive())
    {
        const auto col = glowFor ((int) b.getProperties().getWithDefault ("sec", skin::SecOther), 0);
        if (on)
        {
            for (int i = 3; i >= 1; --i)
            {
                g.setColour (col.withAlpha (0.10f * (4 - i)));
                g.fillRoundedRectangle (r.expanded ((float) i), 5.0f + (float) i);
            }
            g.setGradientFill (juce::ColourGradient (col.brighter (0.2f), 0.0f, r.getY(), col.darker (0.25f), 0.0f, r.getBottom(), false));
        }
        else g.setColour (base.brighter (highlighted || down ? 0.12f : 0.0f));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (on ? col.brighter (0.4f) : col.withAlpha (0.5f));
        g.drawRoundedRectangle (r, 5.0f, 1.2f);
        return;
    }
    auto c = on ? findColour (skin::accent) : base;
    if (highlighted || down) c = on ? c.brighter (0.1f) : c.darker (0.05f);
    g.setColour (c);
    g.fillRoundedRectangle (r, 5.0f);
    if (! on)
    {
        g.setColour (findColour (skin::outline));
        g.drawRoundedRectangle (r, 5.0f, 1.0f);
    }
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& cap)
    : caption (cap), attachment (s, id, slider)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    auto* param = s.getParameter (id);
    slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    addAndMakeVisible (slider);
}

void Knob::lookAndFeelChanged()
{
    // the value box takes its colours from the slider itself, so refresh them when the skin changes
    slider.setColour (juce::Slider::textBoxTextColourId, findColour (skin::text));
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxHighlightColourId, findColour (skin::accent2));
}

void Knob::setSection (int sectionId, int indexInSection)
{
    slider.getProperties().set ("sec", sectionId);
    slider.getProperties().set ("idx", indexInSection);
}

juce::Point<float> Knob::dialCentre()
{
    const auto layout = slider.getLookAndFeel().getSliderLayout (slider);
    return (layout.sliderBounds.getCentre() + slider.getPosition()).toFloat();
}

float Knob::dialRadius()
{
    const auto layout = slider.getLookAndFeel().getSliderLayout (slider);
    return (float) juce::jmin (layout.sliderBounds.getWidth(), layout.sliderBounds.getHeight()) * 0.5f;
}

void Knob::setCompact (juce::Component* popupParent)
{
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setPopupDisplayEnabled (true, true, popupParent);
}

void Knob::resized()
{
    slider.setBounds (getLocalBounds().withTrimmedTop (16));
}

void Knob::paint (juce::Graphics& g)
{
    g.setColour (findColour (skin::caption));
    g.setFont (lumenFont (11.0f, juce::Font::bold));
    g.drawText (caption.toUpperCase(), getLocalBounds().removeFromTop (16), juce::Justification::centred);
}

//==============================================================================
ChoiceBox::ChoiceBox (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& cap)
    : caption (cap)
{
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (id)))
        box.addItemList (choice->choices, 1);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, id, box);
    addAndMakeVisible (box);
}

void ChoiceBox::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (15);
    box.setBounds (r.withHeight (juce::jmin (26, r.getHeight())));
}

void ChoiceBox::paint (juce::Graphics& g)
{
    g.setColour (findColour (skin::caption));
    g.setFont (lumenFont (11.5f, juce::Font::bold));
    g.drawText (caption.toUpperCase(), getLocalBounds().removeFromTop (14), juce::Justification::centredLeft);
}

//==============================================================================
void Panel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    if (auto* lf = dynamic_cast<LumenLookAndFeel*> (&getLookAndFeel()); lf != nullptr && lf->glowActive())
    {
        const auto rim = lf->glowFor (section, 0);
        g.setGradientFill (juce::ColourGradient (findColour (skin::panelHi).brighter (0.05f), 0.0f, r.getY(),
                                                 findColour (skin::panel).darker (0.2f), 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 8.0f);

        for (auto* k : knobs)   // coloured light behind every knob
        {
            const auto c = k->getPosition().toFloat() + k->dialCentre();
            const float rad = k->dialRadius() * 1.9f;
            const auto col = lf->glowFor (section, knobs.indexOf (k));
            g.setGradientFill (juce::ColourGradient (col.withAlpha (0.50f), c.x, c.y, col.withAlpha (0.0f), c.x + rad, c.y, true));
            g.fillEllipse (c.x - rad, c.y - rad, rad * 2.0f, rad * 2.0f);
        }

        for (int i = 0; i < 4; ++i)   // glowing edge, strongest at the border
        {
            g.setColour (rim.withAlpha (0.20f * (1.0f - (float) i / 4.0f)));
            g.drawRoundedRectangle (r.reduced ((float) i), 8.0f - (float) i, 2.0f);
        }
        g.setColour (rim.withAlpha (0.9f));
        g.drawRoundedRectangle (r, 8.0f, 1.2f);
        g.setColour (juce::Colours::white.withAlpha (0.06f));   // top highlight, like a bevelled edge
        g.drawHorizontalLine (2, r.getX() + 8.0f, r.getRight() - 8.0f);

        g.setColour (rim.brighter (0.2f));
        g.fillRoundedRectangle (12.0f, 11.0f, 3.0f, 12.0f, 1.5f);
        g.setColour (findColour (skin::text));
        g.setFont (lumenFont (13.0f, juce::Font::bold));
        g.drawText (title, 22, 7, getWidth() - 100, 20, juce::Justification::centredLeft);
        return;
    }
    g.setColour (findColour (skin::panel));
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (findColour (skin::outline));
    g.drawRoundedRectangle (r, 8.0f, 1.0f);

    g.setColour (findColour (skin::accent));
    g.fillRoundedRectangle (12.0f, 11.0f, 3.0f, 12.0f, 1.5f);
    g.setColour (findColour (skin::text));
    g.setFont (lumenFont (13.0f, juce::Font::bold));
    g.drawText (title, 22, 7, getWidth() - 100, 20, juce::Justification::centredLeft);
}

void Panel::resized()
{
    if (titleComponent != nullptr)
        titleComponent->setBounds (getWidth() - 70, 6, 60, 20);

    auto area = getLocalBounds().reduced (6).withTrimmedTop (22);
    if (! choices.isEmpty())
    {
        auto col = area.removeFromLeft (90);
        const int h = col.getHeight() / choices.size();
        for (auto* c : choices)
            c->setBounds (col.removeFromTop (h).reduced (0, 2));
        area.removeFromLeft (4);
    }
    if (knobs.isEmpty()) return;
    const int w = area.getWidth() / knobs.size();
    for (auto* k : knobs)
        k->setBounds (area.removeFromLeft (w).reduced (1, 0));
}


//==============================================================================
KeyLedOverlay::KeyLedOverlay (juce::MidiKeyboardComponent& k, juce::MidiKeyboardState& st) : keys (k), state (st)
{
    setInterceptsMouseClicks (false, false);
    state.addListener (this);
}

KeyLedOverlay::~KeyLedOverlay()
{
    state.removeListener (this);
    cancelPendingUpdate();
}

void KeyLedOverlay::paint (juce::Graphics& g)
{
    if (! ledFor) return;
    const auto bounds = getLocalBounds().toFloat();
    auto isBlack = [] (int n) { const int pc = n % 12; return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; };

    for (int pass = 0; pass < 2; ++pass)               // white keys first, black keys on top
        for (int n = 0; n < 128; ++n)
        {
            if (isBlack (n) != (pass == 1)) continue;
            auto r = keys.getRectangleForKey (n);
            if (r.isEmpty() || ! r.intersects (bounds)) continue;
            const auto col = ledFor (n);
            const bool down = state.isNoteOn (1, n);

            if (down)   // the whole key lights up while it is held
            {
                g.setColour (col.withAlpha (pass == 0 ? 0.55f : 0.75f));
                g.fillRect (r);
            }
            const float barH = pass == 0 ? 4.5f : 3.0f;
            auto bar = r.removeFromBottom (barH).reduced (pass == 0 ? 1.5f : 2.0f, 0.0f);
            const float glowH = pass == 0 ? 24.0f : 10.0f;
            g.setGradientFill (juce::ColourGradient (col.withAlpha (down ? 0.7f : 0.38f), 0.0f, bar.getY(),
                                                     col.withAlpha (0.0f), 0.0f, bar.getY() - glowH, false));
            g.fillRect (bar.getX(), bar.getY() - glowH, bar.getWidth(), glowH);
            g.setColour (down ? col.brighter (0.5f) : col);
            g.fillRect (bar);
        }
}

//==============================================================================
LicensePanel::LicensePanel (lumen::LicenseManager& l) : license (l)
{
    title.setFont (lumenFont (22.0f, juce::Font::bold));
    title.setJustificationType (juce::Justification::centred);
    body.setFont (lumenFont (14.5f));
    body.setJustificationType (juce::Justification::centred);
    body.setMinimumHorizontalScale (1.0f);
    hint.setFont (lumenFont (13.0f));
    hint.setJustificationType (juce::Justification::centred);

    keyEdit.setFont (lumenFont (17.0f));
    keyEdit.setJustification (juce::Justification::centred);
    keyEdit.setTextToShowWhenEmpty ("LUMEN-XXXXX-XXXXX-XXXXX-XXXXX", juce::Colour (0xff8792a6));
    keyEdit.setInputRestrictions (40, "-abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");
    keyEdit.onReturnKey = [this] { license.activate (keyEdit.getText()); };
    emailEdit.setFont (lumenFont (15.0f));
    emailEdit.setJustification (juce::Justification::centred);
    emailEdit.setTextToShowWhenEmpty ("The email you bought Lumen with", juce::Colour (0xff8792a6));
    emailEdit.setInputRestrictions (120);

    primary.setButtonText ("Activate");
    primary.onClick = [this] { license.activate (keyEdit.getText()); };
    buy1.setButtonText (juce::String::fromUTF8 ("Buy Lumen  \xc2\xb7  $49.99"));
    buy2.setButtonText (juce::String::fromUTF8 ("Buy another license  \xc2\xb7  $49.99"));
    buy1.onClick = buy2.onClick = [this] { buy(); };
    freeBtn.setButtonText ("Free up my computers");
    freeBtn.onClick = [this] { license.freeUpComputers (emailEdit.getText()); };
    otherKeyBtn.setButtonText ("Use a different key");
    otherKeyBtn.onClick = [this] { license.useDifferentKey(); };
    deactivateBtn.setButtonText ("Deactivate this computer");
    deactivateBtn.onClick = [this] { license.deactivate(); };
    closeBtn.onClick = [this] { if (onClose) onClose(); };

    for (auto* c : std::initializer_list<juce::Component*> { &title, &body, &hint, &keyEdit, &emailEdit, &primary, &buy1, &buy2,
                                                             &freeBtn, &otherKeyBtn, &deactivateBtn, &closeBtn })
        addChildComponent (c);
    setInterceptsMouseClicks (true, true);
}

void LicensePanel::buy()
{
    const auto url = license.getPurchaseUrl();
    if (url.isNotEmpty()) juce::URL (url).launchInDefaultBrowser();
}

void LicensePanel::refresh()
{
    using S = lumen::LicenseState;
    const auto s = license.getState();
    const auto msg = license.getMessage();

    const bool entry = s == S::Unlicensed || s == S::Revoked || s == S::Offline;
    const bool limit = s == S::LimitReached;
    const bool ok = s == S::Licensed;
    const bool busy = s == S::Checking;

    title.setText (busy ? "Checking your licence..." : limit ? "Already on " + juce::String (license.getMaxDevices()) + " computers"
                   : ok ? "Lumen is licensed" : s == S::Revoked ? "Licence switched off"
                   : s == S::Offline ? "Can't check your licence" : "Activate Lumen", juce::dontSendNotification);

    juce::String text;
    if (busy) text = "One moment.";
    else if (limit) text = msg + "\n\nEach licence works on " + juce::String (license.getMaxDevices())
                         + " computers. To use Lumen on this one, buy another licence, or deactivate Lumen on one of your other computers"
                           " (open Lumen there, click License, then Deactivate this computer).";
    else if (ok) text = "Key: " + license.getMaskedKey() + "\nThank you for buying Lumen.";
    else if (msg.isNotEmpty()) text = msg;
    else text = "Lumen needs a licence key to make sound. Paste the key from your purchase email. One key works on 2 of your computers.";
    body.setText (text, juce::dontSendNotification);
    hint.setText (limit ? "Can't reach your other computers? Enter the email you bought with and we'll free them up." : "", juce::dontSendNotification);

    title.setVisible (true); body.setVisible (true);
    hint.setVisible (limit);
    keyEdit.setVisible (entry || busy); keyEdit.setEnabled (entry);
    primary.setVisible (entry || busy); primary.setEnabled (entry);
    buy1.setVisible (entry);
    emailEdit.setVisible (limit); freeBtn.setVisible (limit); buy2.setVisible (limit); otherKeyBtn.setVisible (limit);
    deactivateBtn.setVisible (ok);
    closeBtn.setVisible (! busy);
    closeBtn.setButtonText (ok ? "Close" : "Not now");

    for (auto* b : { &primary, &buy2, &freeBtn })
    {
        b->setColour (juce::TextButton::buttonColourId, findColour (skin::accent));
        b->setColour (juce::TextButton::textColourOffId, findColour (skin::onAccent));
    }
    resized();
    repaint();
}

void LicensePanel::resized()
{
    const int w = 480, pad = 28, inner = w - 2 * pad;
    auto textHeight = [inner] (const juce::String& t, float size)
    {
        juce::AttributedString as;
        as.setJustification (juce::Justification::centred);
        as.append (t, lumenFont (size));
        juce::TextLayout layout;
        layout.createLayout (as, (float) inner);
        return (int) std::ceil (layout.getHeight()) + 6;
    };

    struct Item { juce::Component* c; int h; int gapAfter; };
    std::vector<Item> items;
    items.push_back ({ &title, 34, 8 });
    items.push_back ({ &body, textHeight (body.getText(), 14.5f), 16 });
    if (keyEdit.isVisible()) { items.push_back ({ &keyEdit, 40, 12 }); items.push_back ({ &primary, 40, 10 }); }
    if (buy1.isVisible()) items.push_back ({ &buy1, 40, 10 });
    if (hint.isVisible())
    {
        items.push_back ({ &hint, textHeight (hint.getText(), 13.0f), 8 });
        items.push_back ({ &emailEdit, 36, 10 });
        items.push_back ({ &freeBtn, 40, 10 });
        items.push_back ({ &buy2, 40, 10 });
        items.push_back ({ &otherKeyBtn, 34, 10 });
    }
    if (deactivateBtn.isVisible()) items.push_back ({ &deactivateBtn, 40, 10 });
    if (closeBtn.isVisible()) items.push_back ({ &closeBtn, 34, 0 });

    int total = 2 * pad;
    for (auto& it : items) total += it.h + it.gapAfter;
    card = juce::Rectangle<int> (w, total).withCentre (getLocalBounds().getCentre());

    int y = card.getY() + pad;
    for (auto& it : items) { it.c->setBounds (card.getX() + pad, y, inner, it.h); y += it.h + it.gapAfter; }
}

void LicensePanel::paint (juce::Graphics& g)
{
    g.fillAll (findColour (skin::bg).withAlpha (0.9f));
    auto c = card.toFloat();
    g.setColour (findColour (skin::shadow).withMultipliedAlpha (2.0f));
    g.fillRoundedRectangle (c.translated (0.0f, 6.0f), 14.0f);
    g.setColour (findColour (skin::panel));
    g.fillRoundedRectangle (c, 14.0f);
    g.setColour (findColour (skin::outline));
    g.drawRoundedRectangle (c.reduced (0.5f), 14.0f, 1.0f);
    g.setColour (findColour (skin::accent));
    g.fillRoundedRectangle (c.getX() + 28.0f, c.getY() + 14.0f, 40.0f, 4.0f, 2.0f);
}

//==============================================================================
LumenView::LumenView (LumenProcessor& p)
    : proc (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    auto& s = proc.apvts;

    // ---- preset browser
    buildCategoryButtons();
    sortButton.getProperties().set ("small", true);
    sortButton.getProperties().set ("sec", skin::SecFilter);
    sortButton.setTooltip ("Sort the browser by what a sound is for (Hook, Intro, Drop...) or by its type (Rage, Keys, Pads...)");
    sortButton.onClick = [this]
    {
        byUse = ! byUse;
        sortButton.setButtonText (byUse ? "BY USE" : "BY SOUND");
        buildCategoryButtons();
        resized();
        rebuildPresetList();
    };
    addAndMakeVisible (sortButton);
    randomButton.getProperties().set ("small", true);
    randomButton.getProperties().set ("sec", skin::SecFx);
    randomButton.setTooltip ("Make a new random sound. Master volume and the arpeggiator stay as they are.");
    randomButton.onClick = [this]
    {
        proc.randomizeSound();
        rebuildPresetList();
    };
    addAndMakeVisible (randomButton);
    presetList.setModel (this);
    presetList.setRowHeight (24);
    presetList.setOutlineThickness (0);
    addAndMakeVisible (presetList);

    presetName.setJustificationType (juce::Justification::centred);
    presetName.setFont (lumenFont (15.0f, juce::Font::bold));
    addAndMakeVisible (presetName);
    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (1); };
    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);

    // ---- sound panels
    oscPanel.addChoice (new ChoiceBox (s, "oscAWave", "Wave A"));
    oscPanel.addChoice (new ChoiceBox (s, "oscBWave", "Wave B"));
    monoAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, "mono", monoButton);
    oscPanel.setTitleComponent (&monoButton);
    oscPanel.addKnob (new Knob (s, "oscALevel", "Osc A"));
    oscPanel.addKnob (new Knob (s, "oscBMix", "Osc B"));
    oscPanel.addKnob (new Knob (s, "oscBOct", "Oct B"));
    oscPanel.addKnob (new Knob (s, "oscBDetune", "Detune"));
    oscPanel.addKnob (new Knob (s, "sub", "Sub"));
    oscPanel.addKnob (new Knob (s, "unison", "Unison"));
    oscPanel.addKnob (new Knob (s, "uniDetune", "Spread"));

    fmPanel.addChoice (new ChoiceBox (s, "fmRatio", "Ratio"));
    fmPanel.addKnob (new Knob (s, "fmLevel", "Level"));
    fmPanel.addKnob (new Knob (s, "fmIndex", "Index"));
    fmPanel.addKnob (new Knob (s, "fmDecay", "Decay"));
    fmPanel.addKnob (new Knob (s, "fmTine", "Tine"));

    ladderAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, "ladder", ladderButton);
    ladderButton.setTooltip ("24 dB ladder filter (off = 12 dB)");
    filterPanel.setTitleComponent (&ladderButton);
    filterPanel.addKnob (new Knob (s, "cutoff", "Cutoff"));
    filterPanel.addKnob (new Knob (s, "res", "Reso"));
    filterPanel.addKnob (new Knob (s, "fenv", "Env Amt"));
    filterPanel.addKnob (new Knob (s, "keyTrack", "Key Trk"));

    ampPanel.addKnob (new Knob (s, "aA", "Attack"));
    ampPanel.addKnob (new Knob (s, "aD", "Decay"));
    ampPanel.addKnob (new Knob (s, "aS", "Sustain"));
    ampPanel.addKnob (new Knob (s, "aR", "Release"));

    fenvPanel.addKnob (new Knob (s, "fA", "Attack"));
    fenvPanel.addKnob (new Knob (s, "fD", "Decay"));
    fenvPanel.addKnob (new Knob (s, "fS", "Sustain"));
    fenvPanel.addKnob (new Knob (s, "fR", "Release"));

    lfoPanel.addKnob (new Knob (s, "lfoRate", "Rate"));
    lfoPanel.addKnob (new Knob (s, "lfoDelay", "Delay"));
    lfoPanel.addKnob (new Knob (s, "lfoCutoff", "> Filter"));
    lfoPanel.addKnob (new Knob (s, "lfoPitch", "> Pitch"));

    motionPanel.addKnob (new Knob (s, "width", "Width"));
    motionPanel.addKnob (new Knob (s, "tremDepth", "Tremolo"));
    motionPanel.addKnob (new Knob (s, "tremRate", "Rate"));
    motionPanel.addKnob (new Knob (s, "chorus", "Chorus"));

    performPanel.addKnob (new Knob (s, "glide", "Glide"));
    performPanel.addKnob (new Knob (s, "velAmp", "Vel"));
    performPanel.addKnob (new Knob (s, "wheelVib", "Whl Vib"));
    performPanel.addKnob (new Knob (s, "wheelCutoff", "Whl Filt"));
    performPanel.addKnob (new Knob (s, "atCutoff", "AT Filt"));

    fxPanel.addKnob (new Knob (s, "drive", "Drive"));
    fxPanel.addKnob (new Knob (s, "delayMix", "Delay"));
    fxPanel.addKnob (new Knob (s, "delayTime", "Time"));
    fxPanel.addKnob (new Knob (s, "delayFb", "Feedback"));
    fxPanel.addKnob (new Knob (s, "delayLoCut", "Lo Cut"));
    fxPanel.addKnob (new Knob (s, "delayHiCut", "Hi Cut"));
    fxPanel.addKnob (new Knob (s, "reverbMix", "Reverb"));
    fxPanel.addKnob (new Knob (s, "reverbSize", "Size"));

    arpAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, "arpOn", arpButton);
    arpButton.setTooltip ("Arpeggiator: turns the keys you hold into a repeating pattern, in time with your DAW");
    arpPanel.setTitleComponent (&arpButton);
    arpPanel.addChoice (new ChoiceBox (s, "arpRate", "Rate"));
    arpPanel.addChoice (new ChoiceBox (s, "arpPattern", "Pattern"));
    arpPanel.addKnob (new Knob (s, "arpOct", "Octave"));
    arpPanel.addKnob (new Knob (s, "arpGate", "Gate"));
    arpPanel.addKnob (new Knob (s, "arpSwing", "Swing"));

    for (auto* panel : { &oscPanel, &fmPanel, &filterPanel, &ampPanel, &fenvPanel, &lfoPanel, &motionPanel, &performPanel, &fxPanel, &arpPanel })
        addAndMakeVisible (panel);

    masterKnob = std::make_unique<Knob> (s, "master", "Master");
    masterKnob->setSection (skin::SecOther, 0);
    masterKnob->setCompact (this);
    addAndMakeVisible (*masterKnob);

    keyboard.setLowestVisibleKey (36);
    addAndMakeVisible (keyboard);

    rebuildPresetList();

   #if LUMEN_LICENSING
    licenseButton.onClick = [this] { licensePanel->refresh(); licensePanel->setVisible (true); licensePanel->toFront (false); };
    addAndMakeVisible (licenseButton);
    licensePanel = std::make_unique<LicensePanel> (proc.getLicense());
    licensePanel->onClose = [this] { licensePanel->setVisible (false); };
    addChildComponent (*licensePanel);
   #endif
   #if LUMEN_TRIAL
    buyButton.onClick = [] { juce::URL (LUMEN_PURCHASE_URL).launchInDefaultBrowser(); };
    buyButton.setTooltip ("Get the full version of Lumen");
    buyButton.getProperties().set ("small", true);
    addAndMakeVisible (buyButton);
   #endif
    monoButton.getProperties().set ("sec", skin::SecOsc);
    arpButton.getProperties().set ("sec", skin::SecArp);
    ladderButton.getProperties().set ("sec", skin::SecFilter);
    licenseButton.getProperties().set ("sec", skin::SecLfo);
    skinButton.getProperties().set ("sec", skin::SecFx);
    glowButton.getProperties().set ("sec", skin::SecOsc);
    glowButton.getProperties().set ("small", true);
    licenseButton.getProperties().set ("small", true);
    glowButton.setTooltip ("Ambient glow skin: colour-coded LED lighting behind every knob and key");
    glowButton.onClick = [this] { showGlowMenu(); };
    addAndMakeVisible (glowButton);

    keyLeds = std::make_unique<KeyLedOverlay> (keyboard, proc.keyboardState);
    addChildComponent (*keyLeds);
    if (licensePanel != nullptr) licensePanel->toFront (false); // the key prompt stays above everything

    skinButton.setTooltip ("Switch between the light and dark skin");
    skinButton.onClick = [this] { setDark (skinButton.getToggleState(), true); };
    addAndMakeVisible (skinButton);
    dark = proc.darkSkin.load();
    glow = dark ? juce::jlimit (0, (int) skin::GlowOff, proc.glowMode.load()) : (int) skin::GlowOff; // glow needs the dark base
    skinButton.setToggleState (dark, juce::dontSendNotification);
    applySkin(); // colours the keyboard, preset name and every child

    sizeBox.addItem ("Small", 1);
    sizeBox.addItem ("Medium", 2);
    sizeBox.addItem ("Large", 3);
    sizeBox.setTextWhenNothingSelected ("Size");
    sizeBox.setTooltip ("Window size");
    sizeBox.onChange = [this]
    {
        static constexpr float scales[] { 0.78f, 1.0f, 1.25f };
        const int id = sizeBox.getSelectedId();
        if (id > 0 && onSizeChosen) onSizeChosen (scales[id - 1]);
        sizeBox.setSelectedId (0, juce::dontSendNotification); // keep showing "Size"
    };
    addAndMakeVisible (sizeBox);

    setSize (designWidth, designHeight);
    timerCallback(); // show the current preset name immediately
    startTimerHz (15);
}

LumenView::~LumenView()
{
    presetList.setModel (nullptr);
    setLookAndFeel (nullptr);
}

void LumenView::setDark (bool shouldBeDark, bool remember)
{
    dark = shouldBeDark;
    proc.darkSkin = dark;
    if (remember) LumenProcessor::saveDefaultSkin (dark); // new Lumen instances open with this skin
    if (! dark && glow != skin::GlowOff)                    // the glow skin sits on the dark one: going light turns it off
    {
        glow = skin::GlowOff;
        proc.glowMode = glow;
        if (remember) LumenProcessor::saveDefaultGlow (glow);
    }
    skinButton.setToggleState (dark, juce::dontSendNotification);
    applySkin();
}

void LumenView::setGlow (int mode, bool remember)
{
    glow = juce::jlimit (0, (int) skin::GlowOff, mode);
    proc.glowMode = glow;
    if (remember) LumenProcessor::saveDefaultGlow (glow);
    if (glow != skin::GlowOff && ! dark)                    // choosing a glow colour switches to the dark base
    {
        dark = true;
        proc.darkSkin = true;
        if (remember) LumenProcessor::saveDefaultSkin (true);
        skinButton.setToggleState (true, juce::dontSendNotification);
    }
    applySkin();
}

void LumenView::showGlowMenu()
{
    juce::PopupMenu menu;
    for (int i = 0; i < skin::numGlowModes; ++i)
    {
        auto dot = std::make_unique<juce::DrawablePath>();
        juce::Path circle;
        circle.addEllipse (0.0f, 0.0f, 14.0f, 14.0f);
        dot->setPath (circle);
        if (i == skin::GlowMulti)
            dot->setFill (juce::FillType (juce::ColourGradient (juce::Colour (0xffEC4899), 0.0f, 0.0f, juce::Colour (0xff22D3EE), 14.0f, 14.0f, false)));
        else if (i == skin::GlowOff)
            dot->setFill (juce::FillType (juce::Colour (0xff3a4152)));
        else
        {
            LumenLookAndFeel probe;
            probe.setSkin (true, i);
            dot->setFill (juce::FillType (probe.glowFor (skin::SecOther, 0)));
        }
        juce::PopupMenu::Item item (skin::glowNames[i]);
        item.setID (i + 1).setTicked (i == glow).setImage (std::move (dot));
        menu.addItem (std::move (item));
        if (i == skin::GlowIce) menu.addSeparator();
    }
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (glowButton).withMinimumWidth (190),
                        [safe = juce::Component::SafePointer<LumenView> (this)] (int result)
                        { if (safe != nullptr && result > 0) safe->setGlow (result - 1, true); });
}

void LumenView::applySkin()
{
    lnf.setSkin (dark, glow);
    const bool glowing = lnf.glowActive();
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, glowing ? juce::Colour (0xffe9edf6) : dark ? juce::Colour (0xffe6ebf4) : juce::Colours::white);
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, glowing ? juce::Colour (0xff1c212c) : dark ? juce::Colour (0xff2a3142) : juce::Colour (0xff5b6577));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, findColour (skin::outline));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, glowing ? juce::Colours::transparentBlack : findColour (skin::accent).withAlpha (0.85f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, findColour (skin::accent2).withAlpha (0.45f));
    keyboard.setColour (juce::MidiKeyboardComponent::textLabelColourId, findColour (skin::textDim));
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
    keyboard.setColour (juce::MidiKeyboardComponent::upDownButtonBackgroundColourId, findColour (skin::panel));
    keyboard.setColour (juce::MidiKeyboardComponent::upDownButtonArrowColourId, findColour (skin::accent));
    presetName.setColour (juce::Label::backgroundColourId, findColour (skin::panelHi));

    if (glowing)
    {
        const bool multi = glow == skin::GlowMulti;
        const auto single = lnf.glowFor (skin::SecOther, 0);
        keyLeds->ledFor = [multi, single] (int note) { return multi ? LumenLookAndFeel::rainbow ((float) (note - 24) / 84.0f) : single; };
    }
    else keyLeds->ledFor = nullptr;
    keyLeds->setVisible (glowing);

    glowButton.setButtonText ("GLOW: " + juce::String (skin::glowShortNames[glow]));
    glowButton.setToggleState (glowing, juce::dontSendNotification);
    sendLookAndFeelChange(); // every child re-reads the skin colours
    repaint();
}

void LumenView::paint (juce::Graphics& g)
{
    const auto bg = findColour (skin::bg), panel = findColour (skin::panel), outline = findColour (skin::outline),
               accent = findColour (skin::accent), text = findColour (skin::text);
    g.fillAll (bg);

    auto header = getLocalBounds().removeFromTop (54).toFloat();
    if (lnf.glowActive())
    {
        const bool multi = glow == skin::GlowMulti;
        const auto tint = lnf.glowFor (skin::SecOther, 0);
        g.setGradientFill (juce::ColourGradient (panel.brighter (0.08f), 0.0f, 0.0f, bg, 0.0f, 54.0f, false));
        g.fillRect (header);
        // glowing underline: a rainbow in Multi, one colour otherwise
        juce::ColourGradient line (tint, 0.0f, 0.0f, tint, (float) getWidth(), 0.0f, false);
        if (multi)
        {
            line = juce::ColourGradient (LumenLookAndFeel::rainbow (0.0f), 0.0f, 0.0f, LumenLookAndFeel::rainbow (1.0f), (float) getWidth(), 0.0f, false);
            for (int i = 1; i < 6; ++i) line.addColour ((double) i / 6.0, LumenLookAndFeel::rainbow ((float) i / 6.0f));
        }
        g.setGradientFill (line);
        g.setOpacity (0.25f);
        g.fillRect (0.0f, 50.0f, (float) getWidth(), 4.0f);
        g.setGradientFill (line);
        g.fillRect (0.0f, 53.0f, (float) getWidth(), 1.5f);

        // logo in the glow colour(s)
        g.setGradientFill (multi ? juce::ColourGradient (juce::Colour (0xffA855F7), 16.0f, 0.0f, juce::Colour (0xff22D3EE), 120.0f, 0.0f, false)
                                 : juce::ColourGradient (tint.brighter (0.1f), 16.0f, 0.0f, tint, 120.0f, 0.0f, false));
        g.setFont (lumenFont (27.0f, juce::Font::bold));
        g.drawText ("LUMEN", 16, 0, 200, 54, juce::Justification::centredLeft);
       #if LUMEN_TRIAL
        g.setFont (lumenFont (9.5f, juce::Font::bold));
        g.drawText ("FREE TRIAL", 18, 38, 120, 12, juce::Justification::centredLeft);
       #endif

        // light behind the master knob and the piano
        const auto mc = masterKnob->getPosition().toFloat() + masterKnob->dialCentre();
        const float mr = masterKnob->dialRadius() * 1.9f;
        g.setGradientFill (juce::ColourGradient (tint.withAlpha (0.45f), mc.x, mc.y, tint.withAlpha (0.0f), mc.x + mr, mc.y, true));
        g.fillEllipse (mc.x - mr, mc.y - mr, mr * 2.0f, mr * 2.0f);

        auto bed = keyboard.getBounds().toFloat().expanded (3.0f, 4.0f);
        juce::ColourGradient keyLine = line;
        keyLine.point1 = { bed.getX(), 0.0f };
        keyLine.point2 = { bed.getRight(), 0.0f };
        for (int i = 0; i < 4; ++i)
        {
            g.setGradientFill (keyLine);
            g.setOpacity (0.12f + 0.10f * (float) (4 - i) / 4.0f);
            g.fillRoundedRectangle (bed.expanded ((float) (3 - i)), 7.0f);
        }
        g.setGradientFill (keyLine);
        g.setOpacity (0.9f);
        g.fillRoundedRectangle (bed, 5.0f);
    }
    else
    {
        g.setColour (panel); // white header bar
        g.fillRect (header);
        g.setColour (outline);
        g.drawHorizontalLine (54, 0.0f, (float) getWidth());

        g.setColour (accent);
        g.setFont (lumenFont (27.0f, juce::Font::bold));
        g.drawText ("LUMEN", 16, 0, 200, 54, juce::Justification::centredLeft);
       #if LUMEN_TRIAL
        g.setFont (lumenFont (9.5f, juce::Font::bold));
        g.drawText ("FREE TRIAL", 18, 38, 120, 12, juce::Justification::centredLeft);
       #endif
    }

    auto side = browserArea.toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (side, 8.0f);
    if (lnf.glowActive())
    {
        const auto rim = lnf.glowFor (skin::SecLfo, 0);
        for (int i = 0; i < 4; ++i)
        {
            g.setColour (rim.withAlpha (0.20f * (1.0f - (float) i / 4.0f)));
            g.drawRoundedRectangle (side.reduced ((float) i), 8.0f - (float) i, 2.0f);
        }
        g.setColour (rim.withAlpha (0.9f));
        g.drawRoundedRectangle (side.reduced (0.5f), 8.0f, 1.2f);
        g.setColour (rim.brighter (0.2f));
    }
    else
    {
        g.setColour (outline);
        g.drawRoundedRectangle (side.reduced (0.5f), 8.0f, 1.0f);
        g.setColour (accent);
    }
    g.fillRoundedRectangle (side.getX() + 12.0f, side.getY() + 11.0f, 3.0f, 12.0f, 1.5f);
    g.setColour (text);
    g.setFont (lumenFont (13.0f, juce::Font::bold));
    g.drawText ("BROWSER", (int) side.getX() + 22, (int) side.getY() + 7, 150, 20, juce::Justification::centredLeft);
}

void LumenView::resized()
{
    auto r = getLocalBounds();
    auto header = r.removeFromTop (54);
    masterKnob->setBounds (header.removeFromRight (74).reduced (2, 3));
    sizeBox.setBounds (header.removeFromRight (90).withSizeKeepingCentre (84, 26));
    skinButton.setBounds (header.removeFromRight (62).withSizeKeepingCentre (56, 26));
    glowButton.setBounds (header.removeFromRight (122).withSizeKeepingCentre (116, 26));
    randomButton.setBounds (header.removeFromRight (78).withSizeKeepingCentre (72, 26));
    if (licensePanel != nullptr)
    {
        licenseButton.setBounds (header.removeFromRight (76).withSizeKeepingCentre (70, 26));
        licensePanel->setBounds (getLocalBounds());
    }
   #if LUMEN_TRIAL
    buyButton.setBounds (header.removeFromRight (100).withSizeKeepingCentre (94, 26));
   #endif

    auto centre = header.withSizeKeepingCentre (juce::jmin (320, header.getWidth() - 260), 32);
    prevButton.setBounds (centre.removeFromLeft (32));
    nextButton.setBounds (centre.removeFromRight (32));
    presetName.setBounds (centre.reduced (6, 0));

    keyboard.setBounds (r.removeFromBottom (72).reduced (10, 6));
    keyboard.setKeyWidth (19.0f);
    keyLeds->setBounds (keyboard.getBounds());

    r.removeFromTop (8);
    r = r.reduced (10, 0);

    // browser
    browserArea = r.removeFromLeft (196);
    sortButton.setBounds (browserArea.getRight() - 8 - 78, browserArea.getY() + 8, 78, 20);
    auto side = browserArea.reduced (8).withTrimmedTop (30);
    const int cols = 3;
    const int rows = (categoryButtons.size() + cols - 1) / cols;
    auto cats = side.removeFromTop (rows * 27);
    const int bw = cats.getWidth() / cols;
    for (int i = 0; i < categoryButtons.size(); ++i)
        categoryButtons[i]->setBounds (cats.getX() + (i % cols) * bw, cats.getY() + (i / cols) * 27, bw - 3, 24);
    side.removeFromTop (4);
    presetList.setBounds (side);

    r.removeFromLeft (8);
    const int gap = 8;
    const int rowH = (r.getHeight() - 3 * gap) / 4;

    auto row1 = r.removeFromTop (rowH);
    oscPanel.setBounds (row1.removeFromLeft ((int) ((float) row1.getWidth() * 0.59f)));
    row1.removeFromLeft (gap);
    fmPanel.setBounds (row1);
    r.removeFromTop (gap);

    auto row2 = r.removeFromTop (rowH);
    const int third = (row2.getWidth() - 2 * gap) / 3;
    filterPanel.setBounds (row2.removeFromLeft (third));
    row2.removeFromLeft (gap);
    ampPanel.setBounds (row2.removeFromLeft (third));
    row2.removeFromLeft (gap);
    fenvPanel.setBounds (row2);
    r.removeFromTop (gap);

    auto row3 = r.removeFromTop (rowH);
    lfoPanel.setBounds (row3.removeFromLeft (third));
    row3.removeFromLeft (gap);
    motionPanel.setBounds (row3.removeFromLeft (third));
    row3.removeFromLeft (gap);
    performPanel.setBounds (row3);
    r.removeFromTop (gap);

    auto row4 = r;
    arpPanel.setBounds (row4.removeFromRight ((int) ((float) row4.getWidth() * 0.35f)));
    row4.removeFromRight (gap);
    fxPanel.setBounds (row4);
    repaint();
}

void LumenView::buildCategoryButtons()
{
    categoryButtons.clear();
    const auto& cats = byUse ? lumen::getPresetUses() : lumen::getPresetCategories();
    if (! cats.contains (currentCategory)) currentCategory = "All";
    for (const auto& cat : cats)
    {
        auto* b = categoryButtons.add (new juce::TextButton (cat));
        b->setToggleState (cat == currentCategory, juce::dontSendNotification);
        if (cat == "Start") b->setTooltip ("Play this first: the best sounds to start with");
        b->onClick = [this, b]
        {
            currentCategory = b->getButtonText();
            for (auto* other : categoryButtons) other->setToggleState (other == b, juce::dontSendNotification);
            rebuildPresetList();
        };
        addAndMakeVisible (b);
    }
}

void LumenView::rebuildPresetList()
{
    visiblePresets.clear();
    const auto& ps = lumen::getFactoryPresets();
    for (int i = 0; i < (int) ps.size(); ++i)
    {
        const auto& p = ps[(size_t) i];
        const bool match = currentCategory == "All"
                        || (currentCategory == "Start" ? p.start : (byUse ? p.use : p.category) == currentCategory);
        if (match) visiblePresets.add (i);
    }
    presetList.updateContent();
    presetList.selectRow (visiblePresets.indexOf (proc.getCurrentPreset()), true, true);
    presetList.repaint();
}

void LumenView::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (! juce::isPositiveAndBelow (row, visiblePresets.size())) return;
    const auto& preset = lumen::getFactoryPresets()[(size_t) visiblePresets[row]];
    auto r = juce::Rectangle<int> (0, 0, w, h).reduced (0, 2).toFloat();
    if (selected)
    {
        g.setColour (findColour (skin::accent).withAlpha (0.16f));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (findColour (skin::accent));
        g.fillRoundedRectangle (r.getX(), r.getY() + 5, 3.0f, r.getHeight() - 10, 1.5f);
    }
    g.setColour (selected ? findColour (skin::text) : findColour (skin::text).withAlpha (0.8f));
    g.setFont (lumenFont (14.0f));
    g.drawText (preset.name, 12, 0, w - 78, h, juce::Justification::centredLeft);
    if (preset.start)   // "Play this first"
    {
        juce::Path star;
        star.addStar ({ (float) w - 62.0f, (float) h * 0.5f }, 5, 2.6f, 5.6f);
        g.setColour (findColour (skin::accent2));
        g.fillPath (star);
    }
    g.setColour (findColour (skin::textDim));
    g.setFont (lumenFont (10.0f));
    g.drawText ((byUse ? preset.use : preset.category).toUpperCase(), w - 52, 0, 48, h, juce::Justification::centredRight);
}

void LumenView::listBoxItemClicked (int row, const juce::MouseEvent&)
{
    if (juce::isPositiveAndBelow (row, visiblePresets.size()))
        selectPreset (visiblePresets[row]);
}

void LumenView::selectPreset (int index)
{
    proc.loadPreset (index);
}

void LumenView::stepPreset (int delta)
{
    if (visiblePresets.isEmpty()) return;
    int pos = visiblePresets.indexOf (proc.getCurrentPreset());
    pos = (pos < 0) ? 0 : (pos + delta + visiblePresets.size()) % visiblePresets.size();
    selectPreset (visiblePresets[pos]);
}

void LumenView::timerCallback()
{
    if (licensePanel != nullptr)
    {
        const int rev = proc.getLicense().getRevision();
        if (rev != lastLicenseRevision)
        {
            lastLicenseRevision = rev;
            const auto st = proc.getLicense().getState();
            // open by itself when the plugin needs a key, or when a third computer is refused
            if (! licensePanel->isVisible() && st != lumen::LicenseState::Licensed && st != lumen::LicenseState::Checking)
            { licensePanel->setVisible (true); licensePanel->toFront (false); }
            if (licensePanel->isVisible()) licensePanel->refresh();
        }
    }
    const int c = proc.presetChangeCounter.load();
    if (c == lastPresetCounter) return;
    lastPresetCounter = c;
    presetName.setText (proc.getDisplayName(), juce::dontSendNotification);
    presetList.selectRow (visiblePresets.indexOf (proc.getCurrentPreset()), true, true);
    presetList.repaint();
}

//==============================================================================
LumenEditor::LumenEditor (LumenProcessor& p) : AudioProcessorEditor (p), proc (p), view (p)
{
    addAndMakeVisible (view);
    view.onSizeChosen = [this] (float scale) { applyScale (scale); };

    const float savedScale = proc.uiScale.load(); // read before the resize limits trigger a resize
    const float W = (float) LumenView::designWidth, H = (float) LumenView::designHeight;
    setResizable (true, true);
    setResizeLimits ((int) (W * minScale), (int) (H * minScale), (int) (W * maxScale), (int) (H * maxScale));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) W / (double) H);
    ready = true;
    applyScale (savedScale);
}

void LumenEditor::applyScale (float scale)
{
    scale = juce::jlimit (minScale, maxScale, scale);
    setSize (juce::roundToInt ((float) LumenView::designWidth * scale),
             juce::roundToInt ((float) LumenView::designHeight * scale));
}

void LumenEditor::paint (juce::Graphics& g)
{
    g.fillAll (view.findColour (skin::bg));
}

void LumenEditor::resized()
{
    // lay the view out at its design size, then draw it scaled to fit the window
    const float scale = (float) getWidth() / (float) LumenView::designWidth;
    view.setBounds (0, 0, LumenView::designWidth, LumenView::designHeight);
    view.setTransform (juce::AffineTransform::scale (scale));
    if (ready) proc.uiScale = scale; // remembered with the project
}
