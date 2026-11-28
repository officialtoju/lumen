#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <array>
#include <vector>

namespace velvet
{
// Snapshot of parameter values, read once per block by the processor.
struct VoiceParams
{
    int   waveA = 2, waveB = 2;
    float detuneCents = 0.0f, mixB = 0.5f, sub = 0.0f;
    float glideSec = 0.0f;
    float cutoff = 2000.0f, res = 0.1f, fenv = 0.3f, keyTrack = 0.3f;
    float lfoRate = 0.5f, lfoCutoff = 0.0f, lfoPitch = 0.0f;
    float velToFilter = 0.3f;
    juce::ADSR::Parameters ampEnv { 0.01f, 0.5f, 0.7f, 0.5f };
    juce::ADSR::Parameters filtEnv { 0.01f, 0.5f, 0.3f, 0.5f };
};

// PolyBLEP oscillator: band-limited saw/square/triangle with little aliasing.
class Oscillator
{
public:
    void reset (float startPhase = 0.0f) { phase = startPhase; triState = 0.0f; }

    float process (int wave, float inc)
    {
        float out = 0.0f;
        switch (wave)
        {
            case 0: out = std::sin (juce::MathConstants<float>::twoPi * phase); break;
            case 2: out = (2.0f * phase - 1.0f) - blep (phase, inc); break;
            case 1:
            case 3:
            {
                float sq = phase < 0.5f ? 1.0f : -1.0f;
                sq += blep (phase, inc);
                sq -= blep (std::fmod (phase + 0.5f, 1.0f), inc);
                if (wave == 3) { out = sq; break; }
                // integrate the square into a band-limited triangle
                triState = inc * 4.0f * sq + (1.0f - 0.0015f) * triState;
                out = triState;
                break;
            }
            default: break;
        }
        phase += inc;
        if (phase >= 1.0f) phase -= 1.0f;
        return out;
    }

private:
    static float blep (float t, float dt)
    {
        if (t < dt)        { t /= dt;               return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt;   return t * t + t + t + 1.0f; }
        return 0.0f;
    }
    float phase = 0.0f, triState = 0.0f;
};

// Zero-delay-feedback state-variable low-pass (Cytomic/Simper), with soft saturation.
class SVFilter
{
public:
    void reset() { ic1 = ic2 = 0.0f; }
    float process (float x, float cutoffHz, float resonance, float sampleRate)
    {
        cutoffHz = juce::jlimit (20.0f, sampleRate * 0.45f, cutoffHz);
        const float g = std::tan (juce::MathConstants<float>::pi * cutoffHz / sampleRate);
        const float k = 2.0f - 1.95f * juce::jlimit (0.0f, 1.0f, resonance);
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = std::tanh (2.0f * v1 - ic1);
        ic2 = 2.0f * v2 - ic2;
        return v2;
    }
private:
    float ic1 = 0.0f, ic2 = 0.0f;
};

class Voice
{
public:
    void prepare (double sr)
    {
        sampleRate = (float) sr;
        amp.setSampleRate (sr);
        filt.setSampleRate (sr);
    }

    void start (int midiNote, float velocity, bool legato, const VoiceParams& p, juce::uint32 order)
    {
        note = midiNote;
        startOrder = order;
        targetFreq = (float) juce::MidiMessage::getMidiNoteInHertz (midiNote);
        const bool canGlide = p.glideSec > 0.0005f && currentFreq > 0.0f;
        if (! canGlide) currentFreq = targetFreq;
        glideCoeff = canGlide ? 1.0f - std::exp (-1.0f / (p.glideSec * sampleRate)) : 1.0f;

        if (legato && isActive()) return; // keep envelopes running, just slide pitch

        vel = velocity;
        amp.setParameters (p.ampEnv);
        filt.setParameters (p.filtEnv);
        if (! isActive())
        {
            oscA.reset (0.0f);
            oscB.reset (0.37f);
            subOsc.reset (0.0f);
            filter.reset();
        }
        amp.noteOn();
        filt.noteOn();
        held = true;
    }

    void release() { held = false; amp.noteOff(); filt.noteOff(); }
    void kill()    { held = false; amp.reset(); filt.reset(); note = -1; }

    bool isActive() const { return amp.isActive(); }
    bool isHeld() const   { return held; }
    int getNote() const   { return note; }
    juce::uint32 getOrder() const { return startOrder; }

    void render (float* out, int numSamples, const VoiceParams& p, float pitchBendSemis,
                 const float* lfo)
    {
        if (! isActive()) return;
        amp.setParameters (p.ampEnv);
        filt.setParameters (p.filtEnv);

        const float detuneRatio = std::exp2 (p.detuneCents / 1200.0f);
        const float bendRatio   = std::exp2 (pitchBendSemis / 12.0f);
        const float keyMul = std::exp2 (p.keyTrack * (float) (note - 60) / 12.0f);
        const float velMul = 1.0f + p.velToFilter * (vel - 0.7f) * 2.0f;
        const float mixA = 1.0f - 0.5f * p.mixB;
        const float gainVel = 0.3f * (0.35f + 0.65f * vel); // headroom for 12-voice chords

        for (int i = 0; i < numSamples; ++i)
        {
            currentFreq += (targetFreq - currentFreq) * glideCoeff;
            const float vib = std::exp2 (p.lfoPitch * 0.5f * lfo[i] / 12.0f);
            const float f = currentFreq * bendRatio * vib;
            const float incA = f / sampleRate;

            float s = mixA * oscA.process (p.waveA, incA)
                    + p.mixB * 0.8f * oscB.process (p.waveB, incA * detuneRatio)
                    + p.sub * subOsc.process (0, incA * 0.5f);

            const float fe = filt.getNextSample();
            const float octaves = p.fenv * 6.0f * fe + p.lfoCutoff * 2.0f * lfo[i];
            const float fc = p.cutoff * keyMul * velMul * std::exp2 (octaves);
            s = filter.process (s * 0.6f, fc, p.res, sampleRate);

            out[i] += s * amp.getNextSample() * gainVel;
        }
        if (! amp.isActive()) note = -1;
    }

private:
    Oscillator oscA, oscB, subOsc;
    SVFilter filter;
    juce::ADSR amp, filt;
    float sampleRate = 44100.0f;
    float currentFreq = 0.0f, targetFreq = 440.0f, glideCoeff = 1.0f, vel = 1.0f;
    int note = -1;
    bool held = false;
    juce::uint32 startOrder = 0;
};

class SynthEngine
{
public:
    static constexpr int maxVoices = 12;

    void prepare (double sr, int maxBlock)
    {
        sampleRate = sr;
        for (auto& v : voices) v.prepare (sr);
        voiceBuf.assign ((size_t) maxBlock, 0.0f);
        lfoBuf.assign ((size_t) maxBlock, 0.0f);
    }

    void setMono (bool m)
    {
        if (m != mono) { allNotesOff(); mono = m; }
    }

    void allNotesOff()
    {
        for (auto& v : voices) v.kill();
        monoStack.clear();
        sustained.fill (false);
    }

    void handleMidi (const juce::MidiMessage& m, const VoiceParams& p)
    {
        if (m.isNoteOn())             noteOn (m.getNoteNumber(), m.getFloatVelocity(), p);
        else if (m.isNoteOff())       noteOff (m.getNoteNumber(), p);
        else if (m.isPitchWheel())    pitchBend = 2.0f * (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
        else if (m.isSustainPedalOn())  sustain = true;
        else if (m.isSustainPedalOff()) releaseSustain();
        else if (m.isAllNotesOff() || m.isAllSoundOff()) allNotesOff();
    }

    void render (float* out, int numSamples, const VoiceParams& p)
    {
        const float inc = p.lfoRate / (float) sampleRate;
        for (int i = 0; i < numSamples; ++i)
        {
            lfoBuf[(size_t) i] = std::sin (juce::MathConstants<float>::twoPi * lfoPhase);
            lfoPhase += inc;
            if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
        }
        for (auto& v : voices)
            if (v.isActive())
                v.render (out, numSamples, p, pitchBend, lfoBuf.data());
    }

private:
    void noteOn (int n, float vel, const VoiceParams& p)
    {
        sustained[(size_t) n] = false;
        if (mono)
        {
            const bool legato = ! monoStack.isEmpty();
            monoStack.removeFirstMatchingValue (n);
            monoStack.add (n);
            voices[0].start (n, vel, legato, p, ++counter);
            lastVel = vel;
            return;
        }

        Voice* target = nullptr;
        for (auto& v : voices) if (v.getNote() == n && v.isActive()) { target = &v; break; } // retrigger same key
        if (! target) for (auto& v : voices) if (! v.isActive()) { target = &v; break; }
        if (! target) // steal: prefer the oldest released voice, then the oldest held one
        {
            for (int pass = 0; pass < 2 && ! target; ++pass)
                for (auto& v : voices)
                    if ((pass == 1 || ! v.isHeld()) && (! target || v.getOrder() < target->getOrder()))
                        target = &v;
        }
        target->start (n, vel, false, p, ++counter);
    }

    void noteOff (int n, const VoiceParams& p)
    {
        if (mono)
        {
            monoStack.removeFirstMatchingValue (n);
            if (sustain) { sustained[(size_t) n] = true; return; }
            if (monoStack.isEmpty()) voices[0].release();
            else if (voices[0].getNote() == n) voices[0].start (monoStack.getLast(), lastVel, true, p, ++counter);
            return;
        }
        if (sustain) { sustained[(size_t) n] = true; return; }
        for (auto& v : voices)
            if (v.getNote() == n && v.isHeld()) v.release();
    }

    void releaseSustain()
    {
        sustain = false;
        for (auto& v : voices)
            if (v.isHeld() && v.getNote() >= 0 && sustained[(size_t) v.getNote()]
                && ! (mono && ! monoStack.isEmpty()))
                v.release();
        sustained.fill (false);
    }

    std::array<Voice, maxVoices> voices;
    std::vector<float> voiceBuf, lfoBuf;
    std::array<bool, 128> sustained {};
    juce::Array<int> monoStack;
    double sampleRate = 44100.0;
    float pitchBend = 0.0f, lfoPhase = 0.0f, lastVel = 1.0f;
    bool mono = false, sustain = false;
    juce::uint32 counter = 0;
};
}
