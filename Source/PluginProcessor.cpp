#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

namespace
{
const juce::StringArray waveNames { "Sine", "Triangle", "Saw", "Square" };

std::unique_ptr<juce::AudioParameterFloat> fp (const juce::String& id, const juce::String& name,
                                               float lo, float hi, float def, float skewCentre = -1.0f,
                                               const juce::String& label = {})
{
    juce::NormalisableRange<float> r (lo, hi);
    if (skewCentre > lo) r.setSkewForCentre (skewCentre);
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def,
                                                         juce::AudioParameterFloatAttributes().withLabel (label));
}
}

VelvetProcessor::VelvetProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VELVET", createLayout())
{
    setCurrentProgram (0);
}

APVTS::ParameterLayout VelvetProcessor::createLayout()
{
    APVTS::ParameterLayout l;
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "oscAWave", 1 }, "Osc A Wave", waveNames, 2));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "oscBWave", 1 }, "Osc B Wave", waveNames, 2));
    l.add (fp ("oscBDetune", "Osc B Detune", -50.0f, 50.0f, 7.0f, -1.0f, "ct"));
    l.add (fp ("oscBMix", "Osc B Mix", 0.0f, 1.0f, 0.5f));
    l.add (fp ("sub", "Sub Osc", 0.0f, 1.0f, 0.0f));
    l.add (fp ("glide", "Glide", 0.0f, 1.0f, 0.0f, 0.15f, "s"));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "mono", 1 }, "Mono", false));

    l.add (fp ("cutoff", "Cutoff", 20.0f, 18000.0f, 2000.0f, 1000.0f, "Hz"));
    l.add (fp ("res", "Resonance", 0.0f, 1.0f, 0.1f));
    l.add (fp ("fenv", "Filter Env", -1.0f, 1.0f, 0.3f));
    l.add (fp ("keyTrack", "Key Track", 0.0f, 1.0f, 0.3f));

    l.add (fp ("aA", "Amp Attack",  0.001f, 5.0f, 0.005f, 0.5f, "s"));
    l.add (fp ("aD", "Amp Decay",   0.001f, 5.0f, 0.6f,   0.8f, "s"));
    l.add (fp ("aS", "Amp Sustain", 0.0f,   1.0f, 0.7f));
    l.add (fp ("aR", "Amp Release", 0.001f, 6.0f, 0.5f,   0.8f, "s"));
    l.add (fp ("fA", "Filter Attack",  0.001f, 5.0f, 0.005f, 0.5f, "s"));
    l.add (fp ("fD", "Filter Decay",   0.001f, 5.0f, 0.5f,   0.8f, "s"));
    l.add (fp ("fS", "Filter Sustain", 0.0f,   1.0f, 0.3f));
    l.add (fp ("fR", "Filter Release", 0.001f, 6.0f, 0.5f,   0.8f, "s"));

    l.add (fp ("lfoRate", "LFO Rate", 0.05f, 12.0f, 0.5f, 2.0f, "Hz"));
    l.add (fp ("lfoCutoff", "LFO > Cutoff", 0.0f, 1.0f, 0.0f));
    l.add (fp ("lfoPitch", "LFO > Pitch", 0.0f, 1.0f, 0.0f));

    l.add (fp ("drive", "Drive", 0.0f, 1.0f, 0.15f));
    l.add (fp ("chorus", "Chorus", 0.0f, 1.0f, 0.3f));
    l.add (fp ("delayMix", "Delay Mix", 0.0f, 1.0f, 0.0f));
    l.add (fp ("delayTime", "Delay Time", 20.0f, 1500.0f, 375.0f, 400.0f, "ms"));
    l.add (fp ("delayFb", "Delay Feedback", 0.0f, 0.9f, 0.35f));
    l.add (fp ("reverbMix", "Reverb Mix", 0.0f, 1.0f, 0.25f));
    l.add (fp ("reverbSize", "Reverb Size", 0.0f, 1.0f, 0.6f));
    l.add (fp ("master", "Master", -24.0f, 6.0f, -3.0f, -1.0f, "dB"));
    return l;
}

bool VelvetProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void VelvetProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    engine.prepare (sampleRate, samplesPerBlock);
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    chorus.prepare (spec);
    chorus.setCentreDelay (9.0f);
    chorus.setRate (0.6f);
    reverb.prepare (spec);
    delayBuffer.setSize (2, (int) (sampleRate * 2.0) + 1);
    delayBuffer.clear();
    delayWrite = 0;
    delayTimeSmoothed = apvts.getRawParameterValue ("delayTime")->load();
    masterGain.reset (sampleRate, 0.05);
    keyboardState.reset();
}

static float pv (APVTS& s, const char* id) { return s.getRawParameterValue (id)->load(); }

velvet::VoiceParams VelvetProcessor::readParams()
{
    velvet::VoiceParams p;
    p.waveA = (int) pv (apvts, "oscAWave");
    p.waveB = (int) pv (apvts, "oscBWave");
    p.detuneCents = pv (apvts, "oscBDetune");
    p.mixB = pv (apvts, "oscBMix");
    p.sub = pv (apvts, "sub");
    p.glideSec = pv (apvts, "glide");
    p.cutoff = pv (apvts, "cutoff");
    p.res = pv (apvts, "res");
    p.fenv = pv (apvts, "fenv");
    p.keyTrack = pv (apvts, "keyTrack");
    p.lfoRate = pv (apvts, "lfoRate");
    p.lfoCutoff = pv (apvts, "lfoCutoff");
    p.lfoPitch = pv (apvts, "lfoPitch");
    p.ampEnv  = { pv (apvts, "aA"), pv (apvts, "aD"), pv (apvts, "aS"), pv (apvts, "aR") };
    p.filtEnv = { pv (apvts, "fA"), pv (apvts, "fD"), pv (apvts, "fS"), pv (apvts, "fR") };
    return p;
}

void VelvetProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    // merge notes played on the on-screen keyboard
    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    engine.setMono (pv (apvts, "mono") > 0.5f);
    const auto p = readParams();

    float* left = buffer.getWritePointer (0);
    int pos = 0;
    for (const auto meta : midi)
    {
        const int evPos = juce::jlimit (0, n, meta.samplePosition);
        if (evPos > pos) { engine.render (left + pos, evPos - pos, p); pos = evPos; }
        engine.handleMidi (meta.getMessage(), p);
    }
    if (pos < n) engine.render (left + pos, n - pos, p);

    // drive (mono, pre-stereo): warm tanh saturation, level-compensated
    const float drive = pv (apvts, "drive");
    const float dg = 1.0f + drive * 6.0f;
    const float comp = 1.0f / std::sqrt (dg);
    for (int i = 0; i < n; ++i) left[i] = std::tanh (left[i] * dg) * comp;

    const bool stereo = buffer.getNumChannels() > 1;
    if (stereo) buffer.copyFrom (1, 0, buffer, 0, 0, n);

    if (stereo)
    {
        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> ctx (block);

        const float ch = pv (apvts, "chorus");
        chorus.setDepth (0.25f + 0.35f * ch);
        chorus.setMix (ch * 0.6f);
        chorus.setFeedback (0.0f);
        chorus.process (ctx);

        renderDelay (buffer);

        juce::dsp::Reverb::Parameters rp;
        const float rm = pv (apvts, "reverbMix");
        rp.roomSize = 0.3f + 0.69f * pv (apvts, "reverbSize");
        rp.damping = 0.45f;
        rp.width = 1.0f;
        rp.wetLevel = rm * 0.55f;
        rp.dryLevel = 1.0f - rm * 0.4f;
        reverb.setParameters (rp);
        reverb.process (ctx);
    }

    masterGain.setTargetValue (juce::Decibels::decibelsToGain (pv (apvts, "master")));
    for (int i = 0; i < n; ++i)
    {
        const float g = masterGain.getNextValue();
        for (int c = 0; c < buffer.getNumChannels(); ++c)
        {
            auto* d = buffer.getWritePointer (c);
            d[i] = std::tanh (d[i] * g); // gentle safety limiter
        }
    }
}

void VelvetProcessor::renderDelay (juce::AudioBuffer<float>& buffer)
{
    const float mix = pv (apvts, "delayMix");
    const float fb = pv (apvts, "delayFb");
    const float targetMs = pv (apvts, "delayTime");
    const int len = delayBuffer.getNumSamples();
    auto* dl = delayBuffer.getWritePointer (0);
    auto* dr = delayBuffer.getWritePointer (1);
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getWritePointer (1);

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        delayTimeSmoothed += (targetMs - delayTimeSmoothed) * 0.0005f;
        const float delaySamples = juce::jlimit (1.0f, (float) len - 2.0f, delayTimeSmoothed * 0.001f * (float) sr);
        float readPos = (float) delayWrite - delaySamples;
        if (readPos < 0) readPos += (float) len;
        const int i0 = (int) readPos;
        const int i1 = (i0 + 1) % len;
        const float frac = readPos - (float) i0;
        const float wl = dl[i0] + frac * (dl[i1] - dl[i0]);
        const float wr = dr[i0] + frac * (dr[i1] - dr[i0]);

        // ping-pong: left feeds right and vice versa
        dl[delayWrite] = l[i] + wr * fb;
        dr[delayWrite] = wl * fb;
        delayWrite = (delayWrite + 1) % len;

        l[i] += wl * mix;
        r[i] += wr * mix;
    }
}

int VelvetProcessor::getNumPrograms() { return (int) velvet::getFactoryPresets().size(); }

const juce::String VelvetProcessor::getProgramName (int index)
{
    const auto& ps = velvet::getFactoryPresets();
    return juce::isPositiveAndBelow (index, (int) ps.size()) ? ps[(size_t) index].name : juce::String();
}

void VelvetProcessor::setCurrentProgram (int index)
{
    const auto& ps = velvet::getFactoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) ps.size())) return;
    currentPreset = index;

    // reset everything to default, then apply the preset's overrides
    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            rp->setValueNotifyingHost (rp->getDefaultValue());

    for (const auto& [id, value] : ps[(size_t) index].values)
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));

    ++presetChangeCounter;
}

void VelvetProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void VelvetProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentPreset = tree.getProperty ("preset", 0);
            apvts.replaceState (tree);
            ++presetChangeCounter;
        }
}

juce::AudioProcessorEditor* VelvetProcessor::createEditor() { return new VelvetEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VelvetProcessor(); }
