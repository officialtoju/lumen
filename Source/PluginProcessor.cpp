#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

namespace
{
const juce::StringArray waveNames { "Sine", "Triangle", "Saw", "Square" };
const juce::StringArray arpRateNames { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
const juce::StringArray arpPatternNames { "Up", "Down", "Up/Down", "Random", "As Played", "Converge" };
const juce::StringArray ratioNames { "0.5", "1", "2", "3", "3.5", "4", "5", "7", "9", "14" };
constexpr float ratioValues[] { 0.5f, 1.0f, 2.0f, 3.0f, 3.5f, 4.0f, 5.0f, 7.0f, 9.0f, 14.0f };

std::unique_ptr<juce::AudioParameterFloat> fp (const juce::String& id, const juce::String& name,
                                               float lo, float hi, float def, float skewCentre = -1.0f,
                                               const juce::String& label = {})
{
    juce::NormalisableRange<float> r (lo, hi);
    if (skewCentre > lo) r.setSkewForCentre (skewCentre);

    // Readable values with units, e.g. "9.00 kHz", "350 ms", "45%". The unit is part of the
    // text (no separate label) so hosts don't show it twice.
    auto toText = [label] (float v, int) -> juce::String
    {
        if (label == "Hz") return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz"
                                               : juce::String (v, v < 10.0f ? 2 : 0) + " Hz";
        if (label == "s")  return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms"
                                           : juce::String (v, 2) + " s";
        if (label == "ms") return juce::String (juce::roundToInt (v)) + " ms";
        if (label == "dB") return juce::String (v, 1) + " dB";
        if (label == "ct") return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " ct";
        return juce::String (juce::roundToInt (v * 100.0f)) + "%";
    };
    auto fromText = [label] (const juce::String& t) -> float
    {
        float v = t.getFloatValue();
        if (label == "Hz" && t.containsIgnoreCase ("k")) v *= 1000.0f;
        else if (label == "s" && t.containsIgnoreCase ("ms")) v /= 1000.0f;
        else if (label.isEmpty()) v /= 100.0f; // typed as a percentage
        return v;
    };
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (toText)
                                             .withValueFromStringFunction (fromText));
}

// Soft knee above 0.8: transparent for normal levels, never exceeds 1.0.
inline float softClip (float x)
{
    const float a = std::abs (x);
    if (a <= 0.8f) return x;
    return std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f), x);
}
}

LumenProcessor::LumenProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "LUMEN", createLayout()),
      license (makeLicenseOptions())
{
    darkSkin = loadDefaultSkin();
    glowMode = loadDefaultGlow();
    loadPreset (0);
}

lumen::LicenseManager::Options LumenProcessor::makeLicenseOptions()
{
    lumen::LicenseManager::Options o;
    o.baseUrl = LUMEN_LICENSE_URL;
    o.purchaseUrl = LUMEN_PURCHASE_URL;
    o.version = LUMEN_VERSION;
    if (licenseOptionsHook) licenseOptionsHook (o);
    return o;
}

static juce::PropertiesFile::Options skinSettingsOptions()
{
    juce::PropertiesFile::Options o;
    o.applicationName = "Lumen";
    o.filenameSuffix = ".settings";
    o.folderName = "Lumen Audio";
    o.osxLibrarySubFolder = "Application Support";
    return o;
}

bool LumenProcessor::loadDefaultSkin()
{
    juce::PropertiesFile props (skinSettingsOptions());
    return props.getBoolValue ("darkSkin", false);
}

int LumenProcessor::loadDefaultGlow()
{
    juce::PropertiesFile props (skinSettingsOptions());
    return juce::jlimit (0, 11, props.getIntValue ("glowMode", 11));
}

void LumenProcessor::saveDefaultGlow (int mode)
{
    juce::PropertiesFile props (skinSettingsOptions());
    props.setValue ("glowMode", mode);
    props.saveIfNeeded();
}

void LumenProcessor::saveDefaultSkin (bool dark)
{
    juce::PropertiesFile props (skinSettingsOptions());
    props.setValue ("darkSkin", dark);
    props.saveIfNeeded();
}

APVTS::ParameterLayout LumenProcessor::createLayout()
{
    APVTS::ParameterLayout l;
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "oscAWave", 1 }, "Osc A Wave", waveNames, 1));
    l.add (fp ("oscALevel", "Osc A Level", 0.0f, 1.0f, 0.8f));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "oscBWave", 1 }, "Osc B Wave", waveNames, 2));
    l.add (fp ("oscBMix", "Osc B Level", 0.0f, 1.0f, 0.5f));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "oscBOct", 1 }, "Osc B Octave", -2, 2, 0));
    l.add (fp ("oscBDetune", "Osc B Detune", -50.0f, 50.0f, 7.0f, -1.0f, "ct"));
    l.add (fp ("sub", "Sub Osc", 0.0f, 1.0f, 0.0f));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "unison", 1 }, "Unison", 1, 7, 1));
    l.add (fp ("uniDetune", "Unison Spread", 0.0f, 1.0f, 0.35f));
    l.add (fp ("glide", "Glide", 0.0f, 1.0f, 0.0f, 0.15f, "s"));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "mono", 1 }, "Mono", false));

    l.add (fp ("fmLevel", "FM Level", 0.0f, 1.0f, 0.0f));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "fmRatio", 1 }, "FM Ratio", ratioNames, 1));
    l.add (fp ("fmIndex", "FM Index", 0.0f, 1.0f, 0.35f));
    l.add (fp ("fmDecay", "FM Decay", 0.05f, 8.0f, 1.2f, 1.0f, "s"));
    l.add (fp ("fmTine", "Tine", 0.0f, 1.0f, 0.3f));

    l.add (fp ("cutoff", "Cutoff", 20.0f, 18000.0f, 2000.0f, 1000.0f, "Hz"));
    l.add (fp ("res", "Resonance", 0.0f, 1.0f, 0.1f));
    l.add (fp ("fenv", "Filter Env", -1.0f, 1.0f, 0.3f));
    l.add (fp ("keyTrack", "Key Track", 0.0f, 1.0f, 0.3f));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "ladder", 1 }, "Ladder 24 dB", false));

    l.add (fp ("aA", "Amp Attack",  0.001f, 5.0f, 0.005f, 0.5f, "s"));
    l.add (fp ("aD", "Amp Decay",   0.001f, 5.0f, 0.6f,   0.8f, "s"));
    l.add (fp ("aS", "Amp Sustain", 0.0f,   1.0f, 0.7f));
    l.add (fp ("aR", "Amp Release", 0.001f, 6.0f, 0.12f,  0.8f, "s"));
    l.add (fp ("fA", "Filter Attack",  0.001f, 5.0f, 0.005f, 0.5f, "s"));
    l.add (fp ("fD", "Filter Decay",   0.001f, 5.0f, 0.5f,   0.8f, "s"));
    l.add (fp ("fS", "Filter Sustain", 0.0f,   1.0f, 0.3f));
    l.add (fp ("fR", "Filter Release", 0.001f, 6.0f, 0.12f,  0.8f, "s"));

    l.add (fp ("lfoRate", "LFO Rate", 0.05f, 12.0f, 5.0f, 2.0f, "Hz"));
    l.add (fp ("lfoDelay", "LFO Delay", 0.0f, 3.0f, 0.0f, 0.6f, "s"));
    l.add (fp ("lfoCutoff", "LFO > Cutoff", 0.0f, 1.0f, 0.0f));
    l.add (fp ("lfoPitch", "LFO > Pitch", 0.0f, 1.0f, 0.0f));

    l.add (fp ("velAmp", "Velocity", 0.0f, 1.0f, 0.65f));
    l.add (fp ("wheelVib", "Mod Wheel > Vibrato", 0.0f, 1.0f, 0.6f));
    l.add (fp ("wheelCutoff", "Mod Wheel > Cutoff", 0.0f, 1.0f, 0.0f));
    l.add (fp ("atCutoff", "Aftertouch > Cutoff", 0.0f, 1.0f, 0.0f));

    l.add (fp ("width", "Stereo Width", 0.0f, 1.0f, 0.4f));
    l.add (fp ("tremDepth", "Tremolo", 0.0f, 1.0f, 0.0f));
    l.add (fp ("tremRate", "Tremolo Rate", 0.5f, 10.0f, 4.5f, 3.0f, "Hz"));
    l.add (fp ("drive", "Drive", 0.0f, 1.0f, 0.1f));
    l.add (fp ("chorus", "Chorus", 0.0f, 1.0f, 0.3f));
    l.add (fp ("delayMix", "Delay Mix", 0.0f, 1.0f, 0.0f));
    l.add (fp ("delayTime", "Delay Time", 20.0f, 1500.0f, 375.0f, 400.0f, "ms"));
    l.add (fp ("delayFb", "Delay Feedback", 0.0f, 0.9f, 0.35f));
    l.add (fp ("delayLoCut", "Delay Low Cut", 20.0f, 2000.0f, 20.0f, 200.0f, "Hz"));
    l.add (fp ("delayHiCut", "Delay High Cut", 1000.0f, 18000.0f, 18000.0f, 6000.0f, "Hz"));
    l.add (fp ("reverbMix", "Reverb Mix", 0.0f, 1.0f, 0.18f));
    l.add (fp ("reverbSize", "Reverb Size", 0.0f, 1.0f, 0.6f));
    l.add (fp ("master", "Master", -24.0f, 6.0f, -3.0f, -1.0f, "dB"));

    // arpeggiator: turns held keys into a repeating pattern (see Arpeggiator.h)
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "arpOn", 1 }, "Arp On", false));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "arpRate", 1 }, "Arp Rate", arpRateNames, 3));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "arpPattern", 1 }, "Arp Pattern", arpPatternNames, 0));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "arpOct", 1 }, "Arp Octaves", 1, 3, 2));
    l.add (fp ("arpGate", "Arp Gate", 0.05f, 1.0f, 0.6f));
    l.add (fp ("arpSwing", "Arp Swing", 0.0f, 1.0f, 0.0f));
    return l;
}

bool LumenProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void LumenProcessor::prepareToPlay (double sampleRate, int)
{
    // The host's block size is ignored on purpose: everything runs in kMaxChunk pieces,
    // so a host that sends bigger blocks than it announced can't overrun any buffer.
    sr = sampleRate;
    engine.prepare (sampleRate);
    work.setSize (2, lumen::kMaxChunk);
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) lumen::kMaxChunk, 2 };
    chorus.prepare (spec);
    chorus.setCentreDelay (9.0f);
    chorus.setRate (0.6f);
    chorus.setFeedback (0.0f);
    reverb.prepare (spec);
    delayBuffer.setSize (2, (int) (sampleRate * 2.0) + 1);
    delayTimeSmoothed = pv ("delayTime");
    masterGain.reset (sampleRate, 0.05);
    demoGain.reset (sampleRate, 0.05);
    demoGain.setCurrentAndTargetValue (LUMEN_LICENSING && ! license.isUsable() ? 0.0f : 1.0f);
   #if LUMEN_LICENSING
    if (! licenseStarted) { licenseStarted = true; license.start(); } // checks the saved key; no network unless one is saved
   #endif
    masterGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pv ("master")));
    tremPhase = 0.0f;
    clearTails();
    keyboardState.reset();
    arp.reset();
}

void LumenProcessor::reset()
{
    engine.allNotesOff();
    clearTails();
}

void LumenProcessor::clearTails()
{
    chorus.reset();
    reverb.reset();
    delayBuffer.clear();
    work.clear();
    delayWrite = 0;
    dlyLp[0] = dlyLp[1] = dlyHp[0] = dlyHp[1] = 0.0f;
}

lumen::VoiceParams LumenProcessor::readParams() const
{
    lumen::VoiceParams p;
    p.waveA = (int) pv ("oscAWave");
    p.levelA = pv ("oscALevel");
    p.waveB = (int) pv ("oscBWave");
    p.levelB = pv ("oscBMix");
    p.octB = std::round (pv ("oscBOct"));
    p.detuneCents = pv ("oscBDetune");
    p.sub = pv ("sub");
    p.unison = (int) std::round (pv ("unison"));
    p.uniDetune = pv ("uniDetune");
    p.glideSec = pv ("glide");
    p.fmLevel = pv ("fmLevel");
    p.fmRatio = ratioValues[juce::jlimit (0, 9, (int) pv ("fmRatio"))];
    p.fmIndex = pv ("fmIndex");
    p.fmDecay = pv ("fmDecay");
    p.fmTine = pv ("fmTine");
    p.cutoff = pv ("cutoff");
    p.res = pv ("res");
    p.fenv = pv ("fenv");
    p.keyTrack = pv ("keyTrack");
    p.lfoRate = pv ("lfoRate");
    p.lfoDelay = pv ("lfoDelay");
    p.lfoCutoff = pv ("lfoCutoff");
    p.lfoPitch = pv ("lfoPitch");
    p.width = pv ("width");
    p.ladder = pv ("ladder") > 0.5f;
    p.velAmp = pv ("velAmp");
    p.velToFilter = p.velAmp * (0.3f / 0.65f); // same response as before at the default setting
    p.wheelVib = pv ("wheelVib");
    p.wheelCutoff = pv ("wheelCutoff");
    p.atCutoff = pv ("atCutoff");
    p.ampEnv  = { pv ("aA"), pv ("aD"), pv ("aS"), pv ("aR") };
    p.filtEnv = { pv ("fA"), pv ("fD"), pv ("fS"), pv ("fR") };
    return p;
}

LumenProcessor::FxParams LumenProcessor::readFx() const
{
    return { pv ("drive"), pv ("chorus"), pv ("tremDepth"), pv ("tremRate"), pv ("delayMix"),
             pv ("delayTime"), pv ("delayFb"), pv ("delayLoCut"), pv ("delayHiCut"), pv ("reverbMix"), pv ("reverbSize"), pv ("master") };
}

void LumenProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();

    keyboardState.processNextMidiBuffer (midi, 0, n, true); // notes from the on-screen keyboard
    buffer.clear();
    if (n <= 0 || numCh <= 0) return;

    {
        // arpeggiator: held keys become a repeating pattern, locked to the host's beat when the host is playing
        lumen::Arpeggiator::Settings as;
        as.on = pv ("arpOn") > 0.5f;
        as.rate = (int) std::round (pv ("arpRate"));
        as.pattern = (int) std::round (pv ("arpPattern"));
        as.octaves = (int) std::round (pv ("arpOct"));
        as.gate = pv ("arpGate");
        as.swing = pv ("arpSwing");
        double bpm = 0.0, ppq = -1.0;
        bool playing = false;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto b = pos->getBpm()) bpm = *b;
                if (auto q = pos->getPpqPosition()) ppq = *q;
                playing = pos->getIsPlaying();
            }
        runArp (midi, as, bpm, ppq, playing, n);
    }

    engine.setMono (pv ("mono") > 0.5f);
    const auto p = readParams();
    const auto fx = readFx();

    chorus.setDepth (0.25f + 0.35f * fx.chorus);
    chorus.setMix (fx.chorus * 0.6f);
    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = 0.3f + 0.69f * fx.reverbSize;
    rp.damping = 0.45f;
    rp.width = 1.0f;
    rp.wetLevel = fx.reverbMix * 0.55f;
    rp.dryLevel = 1.0f - fx.reverbMix * 0.4f;
    reverb.setParameters (rp);
    masterGain.setTargetValue (juce::Decibels::decibelsToGain (fx.masterDb));

    auto it = midi.cbegin();
    const auto end = midi.cend();

    for (int start = 0; start < n; start += lumen::kMaxChunk)
    {
        const int len = std::min (lumen::kMaxChunk, n - start);
        work.clear();
        float* wl = work.getWritePointer (0);
        float* wr = work.getWritePointer (1);

        int pos = 0;
        for (; it != end; ++it)
        {
            const auto meta = *it;
            if (meta.samplePosition >= start + len) break;
            const int ev = juce::jlimit (0, len, meta.samplePosition - start);
            if (ev > pos) { engine.render (wl + pos, wr + pos, ev - pos, p); pos = ev; }
            engine.handleMidi (meta.getMessage(), p);
        }
        if (pos < len) engine.render (wl + pos, wr + pos, len - pos, p);

        processFx (wl, wr, len, fx);

        buffer.copyFrom (0, start, work, 0, 0, len);
        if (numCh > 1)
            buffer.copyFrom (1, start, work, 1, 0, len);
        else
        {
            buffer.addFrom (0, start, work, 1, 0, len);
            buffer.applyGain (0, start, len, 0.5f);
        }
    }

   #if LUMEN_LICENSING
    applyDemoLimit (buffer);
   #endif

    // events stamped past the end of the block (misbehaving host): still apply them, e.g. note-offs
    for (; it != end; ++it)
        engine.handleMidi ((*it).getMessage(), p);
}

// Runs the arpeggiator over this block's MIDI. When it is off, notes pass straight through (it only keeps track of
// which keys are held, so switching it on mid-note works).
void LumenProcessor::runArp (juce::MidiBuffer& midi, const lumen::Arpeggiator::Settings& s, double bpm, double ppq,
                             bool hostPlaying, int n)
{
    if (! s.on && ! arp.isRunning() && arp.numHeld() == 0 && midi.isEmpty()) return;   // nothing to do
    arp.begin (s, sr, bpm, ppq, hostPlaying, n);
    juce::MidiBuffer out;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        arp.advanceTo (juce::jlimit (0, n, meta.samplePosition));
        if (m.isNoteOn())
        {
            arp.noteOn (m.getNoteNumber(), m.getVelocity());
            if (! s.on) out.addEvent (m, meta.samplePosition);
        }
        else if (m.isNoteOff())
        {
            arp.noteOff (m.getNoteNumber());
            if (! s.on) out.addEvent (m, meta.samplePosition);
        }
        else
        {
            if (m.isAllNotesOff() || m.isAllSoundOff()) arp.allNotesOff();
            out.addEvent (m, meta.samplePosition);
        }
    }
    arp.advanceTo (n);
    arp.end();
    for (const auto& e : arp.events())
        out.addEvent (e.noteOn ? juce::MidiMessage::noteOn (1, e.note, (juce::uint8) e.velocity)
                               : juce::MidiMessage::noteOff (1, e.note), e.sample);
    arp.clearEvents();
    midi.swapWith (out);
}

// Without a valid licence key Lumen makes no sound. Activating a key fades the sound in (no restart needed).
void LumenProcessor::applyDemoLimit (juce::AudioBuffer<float>& buffer)
{
    const int n = buffer.getNumSamples();
    demoGain.setTargetValue (license.isUsable() ? 1.0f : 0.0f);
    if (! demoGain.isSmoothing() && demoGain.getTargetValue() == 1.0f) return;
    for (int i = 0; i < n; ++i)
    {
        const float g = demoGain.getNextValue();
        for (int c = 0; c < buffer.getNumChannels(); ++c) buffer.getWritePointer (c)[i] *= g;
    }
}

void LumenProcessor::processFx (float* l, float* r, int n, const FxParams& fx)
{
    // drive: warm tanh saturation, level-compensated
    if (fx.drive > 0.001f)
    {
        const float dg = 1.0f + fx.drive * 6.0f;
        const float comp = 1.0f / std::sqrt (dg);
        for (int i = 0; i < n; ++i)
        {
            l[i] = std::tanh (l[i] * dg) * comp;
            r[i] = std::tanh (r[i] * dg) * comp;
        }
    }

    // stereo tremolo / auto-pan (classic EP effect)
    {
        const float inc = fx.tremRate / (float) sr;
        for (int i = 0; i < n; ++i)
        {
            if (fx.tremDepth > 0.001f)
            {
                const float s = std::sin (lumen::kTwoPi * tremPhase);
                l[i] *= 1.0f - fx.tremDepth * (0.5f + 0.5f * s);
                r[i] *= 1.0f - fx.tremDepth * (0.5f - 0.5f * s);
            }
            tremPhase += inc;
            if (tremPhase >= 1.0f) tremPhase -= 1.0f;
        }
    }

    juce::dsp::AudioBlock<float> block (work);
    auto sub = block.getSubBlock (0, (size_t) n);
    juce::dsp::ProcessContextReplacing<float> ctx (sub);
    chorus.process (ctx);

    // ping-pong delay
    {
        const int len = delayBuffer.getNumSamples();
        auto* dl = delayBuffer.getWritePointer (0);
        auto* dr = delayBuffer.getWritePointer (1);
        // one-pole filters in the feedback path; skipped at their defaults so older presets are unchanged
        const bool useHi = fx.delayHiCut < 17900.0f, useLo = fx.delayLoCut > 21.0f;
        const float hiA = 1.0f - std::exp (-lumen::kTwoPi * fx.delayHiCut / (float) sr);
        const float loA = 1.0f - std::exp (-lumen::kTwoPi * fx.delayLoCut / (float) sr);
        for (int i = 0; i < n; ++i)
        {
            delayTimeSmoothed += (fx.delayTime - delayTimeSmoothed) * 0.0005f;
            const float delaySamples = juce::jlimit (1.0f, (float) len - 2.0f, delayTimeSmoothed * 0.001f * (float) sr);
            float readPos = (float) delayWrite - delaySamples;
            if (readPos < 0.0f) readPos += (float) len;
            const int i0 = juce::jlimit (0, len - 1, (int) readPos);
            const int i1 = (i0 + 1) % len;
            const float frac = readPos - (float) i0;
            float wl = dl[i0] + frac * (dl[i1] - dl[i0]);
            float wr = dr[i0] + frac * (dr[i1] - dr[i0]);
            if (useHi) // darken each repeat
            {
                dlyLp[0] += hiA * (wl - dlyLp[0]); wl = dlyLp[0];
                dlyLp[1] += hiA * (wr - dlyLp[1]); wr = dlyLp[1];
            }
            if (useLo) // thin out each repeat
            {
                dlyHp[0] += loA * (wl - dlyHp[0]); wl -= dlyHp[0];
                dlyHp[1] += loA * (wr - dlyHp[1]); wr -= dlyHp[1];
            }
            dl[delayWrite] = l[i] + wr * fx.delayFb;
            dr[delayWrite] = wl * fx.delayFb;
            delayWrite = (delayWrite + 1) % len;
            l[i] += wl * fx.delayMix;
            r[i] += wr * fx.delayMix;
        }
    }

    reverb.process (ctx);

    // master level + soft clip; if anything ever goes non-finite, reset instead of blasting noise
    bool bad = false;
    for (int i = 0; i < n; ++i)
    {
        const float g = masterGain.getNextValue();
        l[i] = softClip (l[i] * g);
        r[i] = softClip (r[i] * g);
        if (! (std::abs (l[i]) <= 1.0f) || ! (std::abs (r[i]) <= 1.0f)) bad = true;
    }
    if (bad)
    {
        engine.allNotesOff();
        clearTails();
    }
}

int LumenProcessor::getNumPresets() { return (int) lumen::getFactoryPresets().size(); }

juce::String LumenProcessor::getPresetName (int index) const
{
    const auto& ps = lumen::getFactoryPresets();
    return juce::isPositiveAndBelow (index, (int) ps.size()) ? ps[(size_t) index].name : juce::String();
}

juce::String LumenProcessor::getDisplayName() const
{
    return randomName.isNotEmpty() ? randomName : getPresetName (currentPreset);
}

void LumenProcessor::randomizeSound()
{
    randomizeSound (juce::Random::getSystemRandom());
}

void LumenProcessor::randomizeSound (juce::Random& rnd)
{
    // Parameters the dice leaves alone: output level and the arpeggiator (so a random sound can be played with the arp).
    auto keep = [] (const juce::String& id)
    {
        return id == "master" || id.startsWith ("arp");
    };
    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            if (! keep (rp->paramID))
                rp->setValueNotifyingHost (rp->getDefaultValue());

    auto set = [this] (const char* id, float realValue)
    {
        if (auto* rp = apvts.getParameter (id)) rp->setValueNotifyingHost (rp->convertTo0to1 (realValue));
        else jassertfalse;
    };
    auto between = [&rnd] (float lo, float hi) { return lo + (hi - lo) * rnd.nextFloat(); };
    auto pick = [&rnd] (std::initializer_list<float> options)
    {
        return *(options.begin() + rnd.nextInt ((int) options.size()));
    };
    auto chance = [&rnd] (float p) { return rnd.nextFloat() < p; };

    // waves: 0 sine, 1 triangle, 2 saw, 3 square. FM ratio is an index (see ratioNames).
    enum Kind { Lead, Pluck, Pad, Bell, Keys, Stab, numKinds };
    static const char* const kindNames[numKinds] = { "Lead", "Pluck", "Pad", "Bell", "Keys", "Stab" };
    const int kind = rnd.nextInt (numKinds);

    set ("oscALevel", between (0.7f, 1.0f));
    set ("width", between (0.3f, 0.8f));
    set ("reverbMix", between (0.04f, 0.2f));
    set ("reverbSize", between (0.4f, 0.75f));
    set ("keyTrack", between (0.4f, 0.9f));
    set ("velAmp", 0.65f);
    set ("ladder", chance (0.5f) ? 1.0f : 0.0f);
    set ("lfoRate", between (3.0f, 7.0f));
    set ("lfoDelay", between (0.0f, 0.4f));
    set ("wheelVib", 0.6f);

    const bool bright = chance (0.5f);
    switch (kind)
    {
        case Lead:
            set ("oscAWave", pick ({ 2, 2, 3, 1 }));
            set ("oscBWave", pick ({ 2, 3, 1, 0 }));
            set ("oscBOct", pick ({ 0, 0, 1 }));
            set ("oscBDetune", between (4.0f, 12.0f));
            set ("oscBMix", between (0.2f, 0.5f));
            set ("unison", pick ({ 1, 3, 5, 5, 7 }));
            set ("uniDetune", between (0.3f, 0.7f));
            set ("mono", 1.0f);
            set ("glide", between (0.0f, 0.12f));
            set ("cutoff", between (bright ? 5000.0f : 2500.0f, bright ? 11000.0f : 6000.0f));
            set ("res", between (0.05f, 0.3f));
            set ("fenv", between (0.1f, 0.4f));
            set ("aA", between (0.001f, 0.01f));
            set ("aD", between (0.2f, 0.5f));
            set ("aS", between (0.75f, 0.95f));
            set ("aR", between (0.08f, 0.25f));
            set ("fD", between (0.2f, 0.5f));
            set ("fS", between (0.4f, 0.7f));
            set ("lfoPitch", between (0.0f, 0.35f));
            set ("width", between (0.0f, 0.3f));
            set ("drive", between (0.2f, 0.55f));
            set ("chorus", between (0.1f, 0.35f));
            break;
        case Pluck:
            set ("oscAWave", pick ({ 2, 3, 2, 1 }));
            set ("oscBMix", chance (0.5f) ? between (0.2f, 0.5f) : 0.0f);
            set ("oscBDetune", between (4.0f, 12.0f));
            set ("unison", pick ({ 1, 3, 3, 5 }));
            set ("uniDetune", between (0.2f, 0.5f));
            set ("cutoff", between (1500.0f, 4000.0f));
            set ("res", between (0.1f, 0.3f));
            set ("fenv", between (0.5f, 0.85f));
            set ("aA", 0.001f);
            set ("aD", between (0.2f, 0.5f));
            set ("aS", 0.0f);
            set ("aR", between (0.1f, 0.3f));
            set ("fA", 0.001f);
            set ("fD", between (0.12f, 0.3f));
            set ("fS", 0.0f);
            set ("width", between (0.5f, 0.9f));
            set ("drive", between (0.1f, 0.4f));
            set ("chorus", between (0.1f, 0.3f));
            set ("delayMix", chance (0.5f) ? between (0.1f, 0.25f) : 0.0f);
            set ("delayTime", pick ({ 214.0f, 300.0f, 375.0f }));
            break;
        case Pad:
            set ("oscAWave", pick ({ 2, 2, 1 }));
            set ("oscBWave", pick ({ 2, 1 }));
            set ("oscBDetune", between (5.0f, 12.0f));
            set ("oscBMix", between (0.3f, 0.6f));
            set ("unison", pick ({ 3, 5, 5, 6 }));
            set ("uniDetune", between (0.4f, 0.7f));
            set ("cutoff", between (900.0f, 3500.0f));
            set ("res", between (0.05f, 0.25f));
            set ("fenv", between (0.1f, 0.4f));
            set ("aA", between (0.2f, 1.2f));
            set ("aD", between (0.8f, 2.0f));
            set ("aS", between (0.7f, 0.95f));
            set ("aR", between (1.0f, 2.5f));
            set ("fA", between (0.2f, 1.0f));
            set ("fD", between (0.8f, 2.0f));
            set ("fS", between (0.4f, 0.8f));
            set ("width", between (0.7f, 1.0f));
            set ("drive", between (0.0f, 0.15f));
            set ("chorus", between (0.3f, 0.6f));
            set ("reverbMix", between (0.25f, 0.45f));
            set ("reverbSize", between (0.65f, 0.85f));
            break;
        case Bell:
            set ("oscAWave", 0.0f);
            set ("oscALevel", between (0.3f, 0.8f));
            set ("oscBMix", 0.0f);
            set ("fmLevel", between (0.6f, 1.0f));
            set ("fmRatio", pick ({ 3, 4, 5, 6, 7, 8 }));
            set ("fmIndex", between (0.3f, 0.7f));
            set ("fmDecay", between (0.6f, 2.0f));
            set ("fmTine", between (0.3f, 0.6f));
            set ("cutoff", between (10000.0f, 16000.0f));
            set ("res", 0.0f);
            set ("fenv", 0.0f);
            set ("aA", 0.001f);
            set ("aD", between (0.8f, 2.0f));
            set ("aS", 0.0f);
            set ("aR", between (0.3f, 1.0f));
            set ("width", between (0.5f, 0.8f));
            set ("drive", between (0.0f, 0.25f));
            set ("chorus", between (0.2f, 0.4f));
            set ("reverbMix", between (0.1f, 0.3f));
            break;
        case Keys:
            set ("oscAWave", pick ({ 0, 1, 1 }));
            set ("oscBMix", 0.0f);
            set ("fmLevel", between (0.3f, 0.7f));
            set ("fmRatio", pick ({ 1, 2, 5 }));
            set ("fmIndex", between (0.15f, 0.4f));
            set ("fmDecay", between (0.4f, 1.5f));
            set ("fmTine", between (0.2f, 0.5f));
            set ("cutoff", between (3000.0f, 8000.0f));
            set ("res", between (0.0f, 0.15f));
            set ("fenv", between (0.2f, 0.4f));
            set ("aA", 0.003f);
            set ("aD", between (1.0f, 2.0f));
            set ("aS", between (0.2f, 0.5f));
            set ("aR", between (0.3f, 0.6f));
            set ("fD", between (0.3f, 0.8f));
            set ("fS", between (0.2f, 0.5f));
            set ("width", between (0.4f, 0.8f));
            set ("drive", between (0.0f, 0.2f));
            set ("chorus", between (0.3f, 0.5f));
            set ("tremDepth", chance (0.4f) ? between (0.1f, 0.3f) : 0.0f);
            set ("reverbMix", between (0.1f, 0.25f));
            break;
        case Stab:
        default:
            set ("oscAWave", pick ({ 2, 3 }));
            set ("oscBMix", 0.0f);
            set ("unison", pick ({ 3, 5, 5, 7 }));
            set ("uniDetune", between (0.3f, 0.6f));
            set ("cutoff", between (1500.0f, 3500.0f));
            set ("res", between (0.1f, 0.35f));
            set ("fenv", between (0.5f, 0.8f));
            set ("aA", 0.002f);
            set ("aD", between (0.15f, 0.4f));
            set ("aS", between (0.0f, 0.1f));
            set ("aR", between (0.06f, 0.15f));
            set ("fA", 0.002f);
            set ("fD", between (0.12f, 0.3f));
            set ("fS", between (0.0f, 0.15f));
            set ("width", between (0.6f, 0.9f));
            set ("drive", between (0.3f, 0.55f));
            set ("chorus", between (0.0f, 0.2f));
            break;
    }

    ++randomCount;
    randomName = juce::String ("Random: ") + kindNames[kind] + " " + juce::String (randomCount);
    currentPreset = -1;
    ++presetChangeCounter;
}

void LumenProcessor::loadPreset (int index)
{
    const auto& ps = lumen::getFactoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) ps.size())) return;
    currentPreset = index;
    randomName = {};

    // reset everything to default, then apply the preset's overrides
    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            rp->setValueNotifyingHost (rp->getDefaultValue());

    for (const auto& [id, value] : ps[(size_t) index].values)
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
        else
            jassertfalse; // typo in a preset parameter ID

    ++presetChangeCounter;
}

void LumenProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    state.setProperty ("randomName", randomName, nullptr);
    state.setProperty ("uiScale", uiScale.load(), nullptr);
    state.setProperty ("darkSkin", darkSkin.load(), nullptr);
    state.setProperty ("glowMode", glowMode.load(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void LumenProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentPreset = tree.getProperty ("preset", 0);
            randomName = tree.getProperty ("randomName", "").toString();
            uiScale = (float) tree.getProperty ("uiScale", 0.78f);
            darkSkin = (bool) tree.getProperty ("darkSkin", darkSkin.load());
            glowMode = juce::jlimit (0, 11, (int) tree.getProperty ("glowMode", glowMode.load()));
            apvts.replaceState (tree);
            // replaceState() skips on/off and stepped parameters whose saved value happens to equal the
            // last stored one, even when the live value differs (e.g. Mono). Push every saved value explicitly.
            for (auto* param : getParameters())
                if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
                {
                    const auto child = apvts.state.getChildWithProperty ("id", rp->paramID);
                    if (child.isValid() && child.hasProperty ("value"))
                        rp->setValueNotifyingHost (rp->convertTo0to1 ((float) child.getProperty ("value")));
                }
            ++presetChangeCounter;
        }
}

juce::AudioProcessorEditor* LumenProcessor::createEditor() { return new LumenEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LumenProcessor(); }
