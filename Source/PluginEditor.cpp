#include "PluginEditor.h"

namespace colours
{
// White / grey / blue theme
const juce::Colour bg       { 0xffeef1f6 }; // light grey window
const juce::Colour panel    { 0xffffffff }; // white panels
const juce::Colour panelHi  { 0xfff3f5f9 }; // grey fields (drop-downs, buttons)
const juce::Colour outline  { 0xffd5dbe5 }; // grey borders and knob tracks
const juce::Colour text     { 0xff1d4ed8 }; // blue lettering
const juce::Colour caption  { 0xff3b6fe6 }; // lighter blue for knob captions
const juce::Colour textDim  { 0xff8792a6 }; // grey for secondary text
const juce::Colour accent   { 0xff2563eb }; // blue
const juce::Colour accent2  { 0xff93c5fd }; // light blue (arc gradient start)
const juce::Colour onAccent { 0xffffffff }; // text on blue
const juce::Colour knobTop  { 0xffffffff };
const juce::Colour knobBot  { 0xffdde3ec };
}

//==============================================================================
LumenLookAndFeel::LumenLookAndFeel()
{
    using namespace colours;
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
}

void LumenLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, juce::Slider& s)
{
    using namespace colours;
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float track = 3.0f;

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
    g.setColour (juce::Colour (0xff1e293b).withAlpha (0.10f));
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
    using namespace colours;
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
    using namespace colours;
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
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
    auto c = on ? colours::accent : base;
    if (highlighted || down) c = on ? c.brighter (0.1f) : c.darker (0.05f);
    g.setColour (c);
    g.fillRoundedRectangle (r, 5.0f);
    if (! on)
    {
        g.setColour (colours::outline);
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
    // Set on the slider itself: the value box is created before the knob joins the editor,
    // so it would otherwise pick up the default (dark theme) colours.
    slider.setColour (juce::Slider::textBoxTextColourId, colours::text);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxHighlightColourId, colours::accent2);
    addAndMakeVisible (slider);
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
    g.setColour (colours::caption);
    g.setFont (lumenFont (12.0f, juce::Font::bold));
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
    g.setColour (colours::caption);
    g.setFont (lumenFont (11.5f, juce::Font::bold));
    g.drawText (caption.toUpperCase(), getLocalBounds().removeFromTop (14), juce::Justification::centredLeft);
}

//==============================================================================
void Panel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (colours::outline);
    g.drawRoundedRectangle (r, 8.0f, 1.0f);

    g.setColour (colours::accent);
    g.fillRoundedRectangle (12.0f, 11.0f, 3.0f, 12.0f, 1.5f);
    g.setColour (colours::text);
    g.setFont (lumenFont (13.0f, juce::Font::bold));
    g.drawText (title, 22, 7, getWidth() - 100, 20, juce::Justification::centredLeft);
}

void Panel::resized()
{
    if (titleComponent != nullptr)
        titleComponent->setBounds (getWidth() - 70, 6, 60, 20);

    auto area = getLocalBounds().reduced (8).withTrimmedTop (22);
    if (! choices.isEmpty())
    {
        auto col = area.removeFromLeft (96);
        const int h = col.getHeight() / choices.size();
        for (auto* c : choices)
            c->setBounds (col.removeFromTop (h).reduced (0, 2));
        area.removeFromLeft (8);
    }
    if (knobs.isEmpty()) return;
    const int w = area.getWidth() / knobs.size();
    for (auto* k : knobs)
        k->setBounds (area.removeFromLeft (w).reduced (2, 0));
}

//==============================================================================
LumenView::LumenView (LumenProcessor& p)
    : proc (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    auto& s = proc.apvts;

    // ---- preset browser
    for (const auto& cat : lumen::getPresetCategories())
    {
        auto* b = categoryButtons.add (new juce::TextButton (cat));
        b->setToggleState (cat == currentCategory, juce::dontSendNotification);
        b->onClick = [this, b]
        {
            currentCategory = b->getButtonText();
            for (auto* other : categoryButtons) other->setToggleState (other == b, juce::dontSendNotification);
            rebuildPresetList();
        };
        addAndMakeVisible (b);
    }
    presetList.setModel (this);
    presetList.setRowHeight (24);
    presetList.setOutlineThickness (0);
    addAndMakeVisible (presetList);

    presetName.setJustificationType (juce::Justification::centred);
    presetName.setFont (lumenFont (15.0f, juce::Font::bold));
    presetName.setColour (juce::Label::backgroundColourId, colours::panelHi);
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
    oscPanel.addKnob (new Knob (s, "glide", "Glide"));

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

    performPanel.addKnob (new Knob (s, "velAmp", "Velocity"));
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

    for (auto* panel : { &oscPanel, &fmPanel, &filterPanel, &ampPanel, &fenvPanel, &lfoPanel, &motionPanel, &performPanel, &fxPanel })
        addAndMakeVisible (panel);

    masterKnob = std::make_unique<Knob> (s, "master", "Master");
    masterKnob->setCompact (this);
    addAndMakeVisible (*masterKnob);

    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colours::white);
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff5b6577)); // slate grey
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, colours::outline);
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, colours::accent.withAlpha (0.85f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, colours::accent2.withAlpha (0.45f));
    keyboard.setColour (juce::MidiKeyboardComponent::textLabelColourId, colours::textDim);
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
    keyboard.setColour (juce::MidiKeyboardComponent::upDownButtonBackgroundColourId, colours::panel);
    keyboard.setColour (juce::MidiKeyboardComponent::upDownButtonArrowColourId, colours::accent);
    keyboard.setLowestVisibleKey (36);
    addAndMakeVisible (keyboard);

    rebuildPresetList();
    sendLookAndFeelChange(); // make every child pick up the Lumen theme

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

void LumenView::paint (juce::Graphics& g)
{
    using namespace colours;
    g.fillAll (bg);

    auto header = getLocalBounds().removeFromTop (54).toFloat();
    g.setColour (panel); // white header bar
    g.fillRect (header);
    g.setColour (outline);
    g.drawHorizontalLine (54, 0.0f, (float) getWidth());

    g.setColour (accent);
    g.setFont (lumenFont (27.0f, juce::Font::bold));
    g.drawText ("LUMEN", 16, 5, 200, 30, juce::Justification::centredLeft);
    g.setColour (caption);
    g.setFont (lumenFont (11.5f));
    g.drawText ("R&B  SYNTH", 18, 32, 200, 16, juce::Justification::centredLeft);

    auto side = browserArea.toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (side, 8.0f);
    g.setColour (outline);
    g.drawRoundedRectangle (side.reduced (0.5f), 8.0f, 1.0f);
    g.setColour (accent);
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

    auto centre = header.withSizeKeepingCentre (360, 32);
    prevButton.setBounds (centre.removeFromLeft (32));
    nextButton.setBounds (centre.removeFromRight (32));
    presetName.setBounds (centre.reduced (6, 0));

    keyboard.setBounds (r.removeFromBottom (72).reduced (10, 6));
    keyboard.setKeyWidth (19.0f);

    r.removeFromTop (8);
    r = r.reduced (10, 0);

    // browser
    browserArea = r.removeFromLeft (196);
    auto side = browserArea.reduced (8).withTrimmedTop (26);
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
    oscPanel.setBounds (row1.removeFromLeft ((int) ((float) row1.getWidth() * 0.56f)));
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

    fxPanel.setBounds (r);
    repaint();
}

void LumenView::rebuildPresetList()
{
    visiblePresets.clear();
    const auto& ps = lumen::getFactoryPresets();
    for (int i = 0; i < (int) ps.size(); ++i)
        if (currentCategory == "All" || ps[(size_t) i].category == currentCategory)
            visiblePresets.add (i);
    presetList.updateContent();
    presetList.selectRow (visiblePresets.indexOf (proc.getCurrentProgram()), true, true);
    presetList.repaint();
}

void LumenView::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (! juce::isPositiveAndBelow (row, visiblePresets.size())) return;
    const auto& preset = lumen::getFactoryPresets()[(size_t) visiblePresets[row]];
    auto r = juce::Rectangle<int> (0, 0, w, h).reduced (0, 2).toFloat();
    if (selected)
    {
        g.setColour (colours::accent.withAlpha (0.16f));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (colours::accent);
        g.fillRoundedRectangle (r.getX(), r.getY() + 5, 3.0f, r.getHeight() - 10, 1.5f);
    }
    g.setColour (selected ? colours::text : colours::text.withAlpha (0.8f));
    g.setFont (lumenFont (14.0f));
    g.drawText (preset.name, 12, 0, w - 58, h, juce::Justification::centredLeft);
    g.setColour (colours::textDim);
    g.setFont (lumenFont (10.0f));
    g.drawText (preset.category.toUpperCase(), w - 50, 0, 46, h, juce::Justification::centredRight);
}

void LumenView::listBoxItemClicked (int row, const juce::MouseEvent&)
{
    if (juce::isPositiveAndBelow (row, visiblePresets.size()))
        selectPreset (visiblePresets[row]);
}

void LumenView::selectPreset (int index)
{
    proc.setCurrentProgram (index);
    proc.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withProgramChanged (true));
}

void LumenView::stepPreset (int delta)
{
    if (visiblePresets.isEmpty()) return;
    int pos = visiblePresets.indexOf (proc.getCurrentProgram());
    pos = (pos < 0) ? 0 : (pos + delta + visiblePresets.size()) % visiblePresets.size();
    selectPreset (visiblePresets[pos]);
}

void LumenView::timerCallback()
{
    const int c = proc.presetChangeCounter.load();
    if (c == lastPresetCounter) return;
    lastPresetCounter = c;
    presetName.setText (proc.getProgramName (proc.getCurrentProgram()), juce::dontSendNotification);
    presetList.selectRow (visiblePresets.indexOf (proc.getCurrentProgram()), true, true);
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
    g.fillAll (colours::bg);
}

void LumenEditor::resized()
{
    // lay the view out at its design size, then draw it scaled to fit the window
    const float scale = (float) getWidth() / (float) LumenView::designWidth;
    view.setBounds (0, 0, LumenView::designWidth, LumenView::designHeight);
    view.setTransform (juce::AffineTransform::scale (scale));
    if (ready) proc.uiScale = scale; // remembered with the project
}
