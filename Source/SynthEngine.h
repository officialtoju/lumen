#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <array>
#include <cmath>

#ifndef LUMEN_TRI_BLAMP_SCALE
 #define LUMEN_TRI_BLAMP_SCALE 4.0f
#endif

namespace lumen
{
// All internal processing runs in chunks of at most this many samples, so the plugin is safe
// no matter what block size the host sends (FL Studio can exceed the size it announces).
constexpr int kMaxChunk = 256;
constexpr float kPi = 3.14159265359f;
constexpr float kTwoPi = 6.28318530718f;

inline float wrap01 (float p) { return p - std::floor (p); }

struct VoiceParams
{
    int   waveA = 1, waveB = 2;
    float levelA = 0.8f, levelB = 0.5f, octB = 0.0f, detuneCents = 7.0f, sub = 0.0f, glideSec = 0.0f;
    int   unison = 1;              // 1..7 stacked, detuned copies of oscillator A (the "supersaw" sound)
    float uniDetune = 0.35f;       // 0..1: how far apart the copies are (up to +-60 cents)
    float fmLevel = 0.0f, fmRatio = 1.0f, fmIndex = 0.35f, fmDecay = 1.2f, fmTine = 0.3f;
    float cutoff = 2000.0f, res = 0.1f, fenv = 0.3f, keyTrack = 0.3f, velToFilter = 0.3f;
    float lfoRate = 5.0f, lfoDelay = 0.0f, lfoCutoff = 0.0f, lfoPitch = 0.0f;
    float width = 0.4f;
    bool  ladder = false;          // 24 dB ladder instead of the 12 dB SVF
    float wheelCutoff = 0.0f;      // 0..1 -> mod wheel opens the filter by up to 48 semitones
    float wheelVib = 0.6f;         // mod wheel -> vibrato (0.6 = Lumen's original behaviour)
    float atCutoff = 0.0f;         // 0..1 -> aftertouch opens the filter by up to 24 semitones
    float velAmp = 0.65f;          // velocity -> level (0.65 = original behaviour)
    juce::ADSR::Parameters ampEnv { 0.005f, 0.6f, 0.7f, 0.5f };
    juce::ADSR::Parameters filtEnv { 0.005f, 0.5f, 0.3f, 0.5f };
};

// Band-limited oscillator: sine, triangle (PolyBLAMP), saw and square (PolyBLEP).
class Oscillator
{
public:
    void reset (float startPhase) { phase = startPhase; }

    float process (int wave, float inc)
    {
        inc = std::min (inc, 0.45f);
        float out = 0.0f;
        switch (wave)
        {
            case 0: out = std::sin (kTwoPi * phase); break;
            case 1:
                out = 4.0f * std::abs (phase - 0.5f) - 1.0f;
                out += LUMEN_TRI_BLAMP_SCALE * inc * (blamp (wrap01 (phase + 0.5f), inc) - blamp (phase, inc));
                break;
            case 2: out = 2.0f * phase - 1.0f - blep (phase, inc); break;
            case 3:
                out = phase < 0.5f ? 1.0f : -1.0f;
                out += blep (phase, inc) - blep (wrap01 (phase + 0.5f), inc);
                break;
            default: break;
        }
        phase += inc;
        if (phase >= 1.0f) phase -= 1.0f;
        return out;
    }

    // phase where each waveform crosses zero, so notes start without a click
    static float zeroPhase (int wave) { return wave == 1 ? 0.25f : (wave == 2 ? 0.5f : 0.0f); }

private:
    static float blep (float t, float dt)
    {
        if (t < dt)        { t /= dt;             return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }
    static float blamp (float t, float dt)
    {
        if (t < dt)        { t = t / dt - 1.0f;          return -t * t * t / 3.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt + 1.0f; return t * t * t / 3.0f; }
        return 0.0f;
    }
    float phase = 0.0f;
};

// Zero-delay-feedback state-variable low-pass (Simper). Clean, stable at any setting.
class SVFilter
{
public:
    void reset() { ic1 = ic2 = 0.0f; }
    float process (float x, float cutoffHz, float resonance, float sampleRate)
    {
        cutoffHz = std::clamp (cutoffHz, 20.0f, sampleRate * 0.45f);
        const float g = std::tan (kPi * cutoffHz / sampleRate);
        const float k = 2.0f - 1.9f * std::clamp (resonance, 0.0f, 1.0f);
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        return v2;
    }
private:
    float ic1 = 0.0f, ic2 = 0.0f;
};

// 4-pole (24 dB/oct) zero-delay-feedback ladder low-pass (Zavalishin TPT), with tanh on the
// input stage for a warm, slightly driven sound. Stable at any setting.
class LadderFilter
{
public:
    void reset() { s.fill (0.0f); }
    float process (float x, float cutoffHz, float resonance, float sampleRate)
    {
        cutoffHz = std::clamp (cutoffHz, 20.0f, sampleRate * 0.45f);
        const float g = std::tan (kPi * cutoffHz / sampleRate);
        const float G = g / (1.0f + g), b = 1.0f / (1.0f + g);
        const float k = 3.8f * std::clamp (resonance, 0.0f, 1.0f);
        const float G2 = G * G, G4 = G2 * G2;
        const float S = G2 * G * b * s[0] + G2 * b * s[1] + G * b * s[2] + b * s[3];
        const float y4 = (G4 * x + S) / (1.0f + k * G4);
        float u = std::tanh (x * (1.0f + 0.5f * k) - k * y4); // partial bass make-up for resonance
        for (auto& st : s)
        {
            const float v = (u - st) * G;
            const float y = v + st;
            st = y + v;
            u = y;
        }
        return u;
    }
private:
    std::array<float, 4> s {};
};

// The amp envelope as the voice uses it: an attack or release of nearly 0 ms is a step in the signal, which clicks.
// Each note also fades in over a few milliseconds (see Voice::start), so even a 1 ms attack with detuned, out-of-phase
// unison saws starts cleanly.
constexpr float kMinAttackSec = 0.002f, kMinReleaseSec = 0.005f, kNoteFadeInSec = 0.004f;
inline juce::ADSR::Parameters safeAmpEnv (juce::ADSR::Parameters e)
{
    e.attack = std::max (e.attack, kMinAttackSec);
    e.release = std::max (e.release, kMinReleaseSec);
    return e;
}

class Voice
{
public:
    void prepare (double sr)
    {
        sampleRate = (float) sr;
        amp.setSampleRate (sr);
        filt.setSampleRate (sr);
    }

    void start (int midiNote, float velocity, bool legato, bool allowGlide, const VoiceParams& p,
                juce::uint32 order, float panPos)
    {
        note = midiNote;
        startOrder = order;
        targetFreq = (float) juce::MidiMessage::getMidiNoteInHertz (midiNote);
        const bool glide = allowGlide && p.glideSec > 0.0005f && currentFreq > 0.0f;
        if (! glide) currentFreq = targetFreq;
        glideCoeff = glide ? 1.0f - std::exp (-1.0f / (p.glideSec * sampleRate)) : 1.0f;

        if (legato && isActive()) return; // keep envelopes running, just slide pitch

        vel = velocity;
        pan = panPos;
        amp.setParameters (safeAmpEnv (p.ampEnv));
        filt.setParameters (p.filtEnv);
        if (! isActive())
        {
            fadeIn = 0.0f;                                  // a fresh note fades in over a few milliseconds: no click
            fadeInc = 1.0f / (kNoteFadeInSec * sampleRate);
            oscA.reset (Oscillator::zeroPhase (p.waveA));
            for (int u = 0; u < (int) uni.size(); ++u)      // spread the starting phases so the copies don't line up
                uni[(size_t) u].reset (wrap01 (Oscillator::zeroPhase (p.waveA) + 0.137f * (float) (u + 1)));
            oscB.reset (Oscillator::zeroPhase (p.waveB));
            subOsc.reset (0.0f);
            fmCar = fmMod = tineMod = 0.0f;
            filter.reset();
            ladder.reset();
        }

        // FM / tine envelopes: harder hits are brighter, high notes decay faster (like a real EP)
        const float keyScale = std::exp2 (-(float) (note - 60) / 24.0f);
        fmIdxStart = p.fmIndex * 6.0f * (0.25f + 0.75f * vel);
        fmIdxEnv = 1.0f;
        fmIdxCoeff = std::exp (-1.0f / (std::max (0.02f, p.fmDecay * keyScale) * sampleRate));
        tineIdx = 2.5f * (0.3f + 0.7f * vel);
        tineIdxCoeff = std::exp (-1.0f / (0.07f * keyScale * sampleRate));
        tineAmp = 1.0f;
        tineAmpCoeff = std::exp (-1.0f / (0.45f * keyScale * sampleRate));

        vibFade = p.lfoDelay > 0.001f ? 0.0f : 1.0f;
        vibFadeInc = p.lfoDelay > 0.001f ? 1.0f / (p.lfoDelay * sampleRate) : 1.0f;

        amp.noteOn();
        filt.noteOn();
        held = true;
    }

    void release() { held = false; amp.noteOff(); filt.noteOff(); }
    void kill()    { held = false; amp.reset(); filt.reset(); note = -1; fadeIn = 1.0f; }

    bool isActive() const { return amp.isActive(); }
    bool isHeld() const   { return held; }
    int getNote() const   { return note; }
    juce::uint32 getOrder() const { return startOrder; }

    void render (float* outL, float* outR, int numSamples, const VoiceParams& p, float pitchBendSemis,
                 const float* lfo, float vibDepth, float cutoffModSemis)
    {
        if (! isActive()) return;
        amp.setParameters (safeAmpEnv (p.ampEnv));
        filt.setParameters (p.filtEnv);

        const float detuneRatio = std::exp2 (p.detuneCents / 1200.0f + p.octB);

        // Unison: extra detuned copies of oscillator A, spread evenly above and below the pitch.
        const int uniCount = std::clamp (p.unison, 1, 7) - 1;
        std::array<float, 6> uniRatio {};
        const float uniSteps = (float) ((uniCount + 1) / 2);
        for (int u = 0; u < uniCount; ++u)
        {
            const float pos = (u % 2 == 0 ? 1.0f : -1.0f) * (float) (u / 2 + 1) / uniSteps;
            uniRatio[(size_t) u] = std::exp2 (pos * p.uniDetune * 60.0f / 1200.0f);
        }
        const float uniGain = 1.0f / std::sqrt ((float) (uniCount + 1));
        const float bendRatio   = std::exp2 (pitchBendSemis / 12.0f);
        const float keyMul = std::exp2 (p.keyTrack * (float) (note - 60) / 12.0f);
        const float velMul = 1.0f + p.velToFilter * (vel - 0.7f) * 2.0f;
        const float gain = 0.3f * (1.0f - p.velAmp * (1.0f - vel)); // headroom for 12-voice chords
        const float modMul = std::exp2 (cutoffModSemis / 12.0f);
        const float angle = (std::clamp (pan * p.width, -1.0f, 1.0f) + 1.0f) * kPi * 0.25f;
        const float panL = std::cos (angle) * 1.41421356f, panR = std::sin (angle) * 1.41421356f;
        const bool useFm = p.fmLevel > 0.0001f;

        for (int i = 0; i < numSamples; ++i)
        {
            currentFreq += (targetFreq - currentFreq) * glideCoeff;
            const float lfoV = lfo[i] * vibFade;
            if (vibFade < 1.0f) vibFade = std::min (1.0f, vibFade + vibFadeInc);

            float f = currentFreq * bendRatio;
            if (vibDepth > 0.0f) f *= std::exp2 (vibDepth * 0.5f * lfoV / 12.0f); // up to +-0.5 semitone
            const float inc = f / sampleRate;

            float a = oscA.process (p.waveA, inc);
            for (int u = 0; u < uniCount; ++u)                // the extra detuned copies
                a += uni[(size_t) u].process (p.waveA, inc * uniRatio[(size_t) u]);
            float s = p.levelA * a * uniGain
                    + p.levelB * 0.8f * oscB.process (p.waveB, inc * detuneRatio)
                    + p.sub * subOsc.process (0, inc * 0.5f);

            if (useFm)
            {
                const float idx = fmIdxStart * (0.12f + 0.88f * fmIdxEnv);
                fmIdxEnv *= fmIdxCoeff;
                const float car = kTwoPi * fmCar;
                const float body = std::sin (car + idx * std::sin (kTwoPi * fmMod));

                const float tineInc = inc * 14.0f;
                const float tineGate = std::clamp ((0.45f - tineInc) * 10.0f, 0.0f, 1.0f); // avoid aliasing up high
                float tine = 0.0f;
                if (p.fmTine > 0.0f && tineGate > 0.0f && tineAmp > 1.0e-4f)
                    tine = tineGate * tineAmp * std::sin (car + tineIdx * std::sin (kTwoPi * tineMod));
                tineAmp *= tineAmpCoeff;
                tineIdx *= tineIdxCoeff;

                s += p.fmLevel * (0.8f * body + 0.5f * p.fmTine * tine);
                fmCar = wrap01 (fmCar + inc);
                fmMod = wrap01 (fmMod + inc * p.fmRatio);
                tineMod = wrap01 (tineMod + tineInc);
            }

            const float fe = filt.getNextSample();
            const float octaves = p.fenv * 6.0f * fe + p.lfoCutoff * 2.0f * lfoV;
            const float fc = p.cutoff * keyMul * velMul * modMul * std::exp2 (octaves);
            const float filtered = p.ladder ? ladder.process (s * 0.6f, fc, p.res, sampleRate)
                                            : filter.process (s * 0.6f, fc, p.res, sampleRate);
            float fade = 1.0f;
            if (fadeIn < 1.0f)
            {
                fadeIn = std::min (1.0f, fadeIn + fadeInc);
                fade = fadeIn * fadeIn * (3.0f - 2.0f * fadeIn);   // smoothstep
            }
            const float y = filtered * amp.getNextSample() * gain * fade;

            outL[i] += y * panL;
            outR[i] += y * panR;
        }
        if (! amp.isActive()) note = -1;
    }

private:
    Oscillator oscA, oscB, subOsc;
    std::array<Oscillator, 6> uni;
    SVFilter filter;
    LadderFilter ladder;
    juce::ADSR amp, filt;
    float sampleRate = 44100.0f;
    float currentFreq = 0.0f, targetFreq = 440.0f, glideCoeff = 1.0f, vel = 1.0f, pan = 0.0f;
    float fmCar = 0.0f, fmMod = 0.0f, tineMod = 0.0f;
    float fmIdxStart = 0.0f, fmIdxEnv = 0.0f, fmIdxCoeff = 0.0f;
    float tineIdx = 0.0f, tineIdxCoeff = 0.0f, tineAmp = 0.0f, tineAmpCoeff = 0.0f;
    float vibFade = 1.0f, vibFadeInc = 1.0f;
    float fadeIn = 1.0f, fadeInc = 0.0f;
    int note = -1;
    bool held = false;
    juce::uint32 startOrder = 0;
};

// Fixed-capacity stack of held notes for mono mode (no allocation on the audio thread).
struct NoteStack
{
    std::array<int, 128> notes {};
    int count = 0;
    void clear() { count = 0; }
    bool isEmpty() const { return count == 0; }
    int last() const { return notes[(size_t) count - 1]; }
    void remove (int n)
    {
        for (int i = 0; i < count; ++i)
            if (notes[(size_t) i] == n)
            {
                for (int j = i; j < count - 1; ++j) notes[(size_t) j] = notes[(size_t) j + 1];
                --count;
                return;
            }
    }
    void push (int n) { remove (n); if (count < 128) notes[(size_t) count++] = n; }
};

class SynthEngine
{
public:
    static constexpr int maxVoices = 12;

    void prepare (double sr)
    {
        sampleRate = sr;
        for (auto& v : voices) v.prepare (sr);
        allNotesOff();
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
        sustain = false;
    }

    void handleMidi (const juce::MidiMessage& m, const VoiceParams& p)
    {
        if (m.isNoteOn())               noteOn (m.getNoteNumber(), m.getFloatVelocity(), p);
        else if (m.isNoteOff())         noteOff (m.getNoteNumber(), p);
        else if (m.isPitchWheel())      pitchBend = 2.0f * (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
        else if (m.isSustainPedalOn())  sustain = true;
        else if (m.isSustainPedalOff()) releaseSustain();
        else if (m.isAllNotesOff() || m.isAllSoundOff()) allNotesOff();
        else if (m.isController() && m.getControllerNumber() == 1) modWheel = (float) m.getControllerValue() / 127.0f;
        else if (m.isChannelPressure()) aftertouch = (float) m.getChannelPressureValue() / 127.0f;
    }

    // Accepts any length: splits internally into chunks of kMaxChunk.
    void render (float* outL, float* outR, int numSamples, const VoiceParams& p)
    {
        while (numSamples > 0)
        {
            const int len = std::min (numSamples, kMaxChunk);
            renderChunk (outL, outR, len, p);
            outL += len; outR += len; numSamples -= len;
        }
    }

private:
    void renderChunk (float* outL, float* outR, int n, const VoiceParams& p)
    {
        const float inc = p.lfoRate / (float) sampleRate;
        for (int i = 0; i < n; ++i)
        {
            lfoBuf[(size_t) i] = std::sin (kTwoPi * lfoPhase);
            lfoPhase += inc;
            if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
        }
        // smooth controller moves so filter sweeps don't zipper
        wheelSm += (modWheel - wheelSm) * 0.25f;
        atSm += (aftertouch - atSm) * 0.25f;
        const float vibDepth = std::clamp (p.lfoPitch + wheelSm * p.wheelVib, 0.0f, 1.0f);
        const float cutoffMod = p.wheelCutoff * 48.0f * wheelSm + p.atCutoff * 24.0f * atSm;
        for (auto& v : voices)
            if (v.isActive())
                v.render (outL, outR, n, p, pitchBend, lfoBuf.data(), vibDepth, cutoffMod);
    }

    void noteOn (int n, float vel, const VoiceParams& p)
    {
        if (n < 0 || n > 127) return;
        sustained[(size_t) n] = false;
        if (mono)
        {
            const bool legato = ! monoStack.isEmpty();
            monoStack.push (n);
            voices[0].start (n, vel, legato, true, p, ++counter, 0.0f);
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
        static constexpr float pans[8] = { -0.9f, 0.7f, -0.4f, 0.95f, -0.75f, 0.35f, -0.15f, 0.55f };
        ++counter;
        target->start (n, vel, false, false, p, counter, pans[counter % 8]);
    }

    void noteOff (int n, const VoiceParams& p)
    {
        if (n < 0 || n > 127) return;
        if (mono)
        {
            monoStack.remove (n);
            if (sustain) { sustained[(size_t) n] = true; return; }
            if (monoStack.isEmpty()) voices[0].release();
            else if (voices[0].getNote() == n) voices[0].start (monoStack.last(), lastVel, true, true, p, ++counter, 0.0f);
            return;
        }
        if (sustain) { sustained[(size_t) n] = true; return; }
        for (auto& v : voices)
            if (v.getNote() == n && v.isHeld()) v.release();
    }

    void releaseSustain()
    {
        sustain = false;
        if (mono)
        {
            if (monoStack.isEmpty()) voices[0].release();
        }
        else
        {
            for (auto& v : voices)
                if (v.isHeld() && v.getNote() >= 0 && sustained[(size_t) v.getNote()])
                    v.release();
        }
        sustained.fill (false);
    }

    std::array<Voice, maxVoices> voices;
    std::array<float, kMaxChunk> lfoBuf {};
    std::array<bool, 128> sustained {};
    NoteStack monoStack;
    double sampleRate = 44100.0;
    float pitchBend = 0.0f, modWheel = 0.0f, aftertouch = 0.0f, wheelSm = 0.0f, atSm = 0.0f;
    float lfoPhase = 0.0f, lastVel = 1.0f;
    bool mono = false, sustain = false;
    juce::uint32 counter = 0;
};
}
