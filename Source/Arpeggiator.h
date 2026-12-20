#pragma once
// Lumen's arpeggiator. Plain C++ (no JUCE), so it can be tested on its own: Tools/ArpTest.cpp.
//
// Use, once per audio block:
//   arp.begin (settings, sampleRate, hostBpm, hostPpq, hostIsPlaying, blockLength);
//   for each incoming MIDI event, in time order:
//       arp.advanceTo (event position);  then  arp.noteOn / arp.noteOff / arp.allNotesOff
//   arp.advanceTo (blockLength);  arp.end();
//   then play arp.events() (note-ons and note-offs with their sample positions) and call arp.clearEvents().
//
// While the arpeggiator is switched on, the keys you hold are not played directly: they are turned into a
// repeating pattern. Steps lock to the host's beat grid when the host is playing; otherwise the first key you press
// starts the pattern at once, at the host's tempo (or 140 BPM when there is none, e.g. the standalone app).
//
// A key you press always sounds right away, even between two grid steps: the first key of a pattern plays its first
// step on the spot, and a key added to a running pattern plays itself on the spot. The pattern then carries on
// on the grid. (Skipped when the next grid step is only a few milliseconds away, to avoid a double hit. Keys that
// arrive on the same sample, like a chord from the piano roll, count as one press.)
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace lumen
{
// Step lengths in quarter-note beats: 1/4, 1/8, 1/8 triplet, 1/16, 1/16 triplet, 1/32.
constexpr double kArpRateBeats[] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
constexpr int kNumArpRates = 6;
enum ArpPattern { ArpUp = 0, ArpDown, ArpUpDown, ArpRandom, ArpAsPlayed, ArpConverge, kNumArpPatterns };
constexpr double kArpFallbackBpm = 140.0;

class Arpeggiator
{
public:
    struct Settings
    {
        bool on = false;
        int rate = 3;          // index into kArpRateBeats
        int pattern = ArpUp;
        int octaves = 1;       // 1..3
        float gate = 0.6f;     // how much of each step the note is held (0.05..1)
        float swing = 0.0f;    // 0..1: every second step is pushed later (1 = half a step)
    };
    struct Event { int sample; bool noteOn; int note; int velocity; };

    void reset()
    {
        held.clear();
        events_.clear();
        sounding = -1;
        running = false;
        wasOn = false;
        stepPos = 0;
        clockNext = 0.0;
        pending = false;
    }

    void begin (const Settings& s, double sampleRate, double hostBpm, double hostPpq, bool hostPlaying, int blockLength)
    {
        settings = s;
        settings.rate = clampInt (settings.rate, 0, kNumArpRates - 1);
        settings.pattern = clampInt (settings.pattern, 0, kNumArpPatterns - 1);
        settings.octaves = clampInt (settings.octaves, 1, 3);
        settings.gate = std::min (1.0f, std::max (0.05f, settings.gate));
        settings.swing = std::min (1.0f, std::max (0.0f, settings.swing));
        blockLen = blockLength;
        cursor = 0;
        sampleRate_ = sampleRate;

        sync = hostPlaying && hostBpm > 0.0 && hostPpq >= 0.0;
        const double bpm = hostBpm > 0.0 ? hostBpm : kArpFallbackBpm;
        samplesPerBeat = sampleRate * 60.0 / bpm;
        rateBeats = kArpRateBeats[settings.rate];
        stepSamples = samplesPerBeat * rateBeats;
        clock0 = sync ? hostPpq : clockNext;

        if (settings.on && ! wasOn)
        {
            // keys that were already sounding as ordinary notes: let them go, the pattern takes over
            for (const auto& h : held) events_.push_back ({ 0, false, h.note, 0 });
            running = false;
        }
        if (! settings.on && wasOn)
        {
            stopSounding (0);
            running = false;
            pending = false;
        }
        wasOn = settings.on;

        if (settings.on && running && sync)
        {
            // follow the host's position (it can loop or jump). A step that was just played, even a hair early, isn't played twice.
            const long kr = firstStepAtOrAfter (clock0);
            if (kr != k - 1) k = kr;
        }
        if (settings.on && ! running && ! held.empty()) { startRunning(); requestNow (-1, 0); }   // switched on while keys are held
    }

    void noteOn (int note, int velocity)
    {
        for (auto& h : held) if (h.note == note) { h.vel = velocity; return; }
        held.push_back ({ note, velocity });
        if (! settings.on) return;
        if (! running) { startRunning(); requestNow (-1, 0); }   // first key: play step 0 now instead of waiting for the grid
        else requestNow (note, velocity);                          // key added to a running pattern: play it now
    }

    void noteOff (int note)
    {
        held.erase (std::remove_if (held.begin(), held.end(), [note] (const Held& h) { return h.note == note; }), held.end());
        if (held.empty())
        {
            pending = false;
            if (running) { stopSounding (cursor); running = false; }
        }
    }

    void allNotesOff()
    {
        held.clear();
        pending = false;
        if (running) stopSounding (cursor);
        running = false;
    }

    // Generates the note-ons and note-offs that fall before sample `position` of this block.
    void advanceTo (int position)
    {
        position = clampInt (position, 0, blockLen);
        if (pending && position > pendingAt) playPending();   // all the keys pressed on that sample are in: play now
        while (true)
        {
            const double inf = std::numeric_limits<double>::infinity();
            const double tOff = sounding >= 0 ? offTime : inf;
            const double tStep = (settings.on && running) ? stepTime (k) : inf;
            const double t = std::min (tOff, tStep);
            if (t >= (double) position) break;
            const int at = std::max (cursor, (int) std::floor (t + 1.0e-9));
            if (tOff <= tStep)
            {
                events_.push_back ({ at, false, sounding, 0 });
                sounding = -1;
            }
            else
            {
                fireStep (at, tStep);
            }
        }
        cursor = std::max (cursor, position);
    }

    void end()
    {
        advanceTo (blockLen);
        clockNext = clock0 + (double) blockLen / samplesPerBeat;
        offTime -= (double) blockLen;
    }

    std::vector<Event>& events() { return events_; }
    void clearEvents() { events_.clear(); }
    bool isRunning() const { return running; }
    int numHeld() const { return (int) held.size(); }

private:
    struct Held { int note; int vel; };
    struct Pick { int note; int vel; };

    static int clampInt (int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

    // position of step n in beats; odd steps are pushed later by the swing amount
    double stepBeat (long n) const { return (double) n * rateBeats + ((n & 1) ? (double) settings.swing * 0.5 * rateBeats : 0.0); }
    double stepTime (long n) const { return (stepBeat (n) - clock0) * samplesPerBeat; }

    long firstStepAtOrAfter (double beat) const
    {
        long n = std::max (0L, (long) std::floor (beat / rateBeats) - 1);
        while (stepBeat (n) < beat - 1.0e-6) ++n;
        return n;
    }

    void startRunning()
    {
        running = true;
        stepPos = 0;
        if (sync)
        {
            k = firstStepAtOrAfter (clock0 + (double) cursor / samplesPerBeat);
        }
        else
        {
            k = 0;                                           // start right now
            clock0 = -(double) cursor / samplesPerBeat;      // so that step 0 lands on this sample
        }
    }

    // A key was pressed: sound it right away (at the sample of the key press). note < 0 means "the pattern's next step".
    // It is played when the position moves past that sample, so keys pressed together are heard as one chord.
    void requestNow (int note, int velocity)
    {
        if (pending && pendingNote < 0) return;                  // a first-step request already covers these keys
        if (pending && note >= 0) return;                        // several new keys at once: the first one is played
        pending = true;
        pendingAt = cursor;
        pendingNote = note;
        pendingVel = velocity;
    }

    void playPending()
    {
        pending = false;
        if (! settings.on || ! running || held.empty()) return;
        // the next grid step is about to play anyway: don't double up right before it
        const double minGap = std::min (0.15 * stepSamples, 0.015 * sampleRate_);
        if (stepTime (k) - (double) pendingAt < minGap) return;
        const int at = pendingAt;
        int note = pendingNote, vel = pendingVel;
        if (note < 0)
        {
            const Pick pk = pick();
            if (pk.note < 0) return;
            note = pk.note; vel = pk.vel;
            ++stepPos;                                           // that was the pattern's step 0
        }
        if (sounding >= 0) events_.push_back ({ at, false, sounding, 0 });
        events_.push_back ({ at, true, note, clampInt (vel, 1, 127) });
        sounding = note;
        offTime = std::max ((double) at + stepSamples * (double) settings.gate, (double) at + 1.0);
    }

    void stopSounding (int at)
    {
        if (sounding >= 0) events_.push_back ({ at, false, sounding, 0 });
        sounding = -1;
    }

    Pick pick()
    {
        // the notes to play: every held key, repeated up to `octaves` octaves higher
        std::vector<Held> asc = held;
        std::sort (asc.begin(), asc.end(), [] (const Held& a, const Held& b) { return a.note < b.note; });
        auto expand = [this] (const std::vector<Held>& in)
        {
            std::vector<Held> out;
            for (int o = 0; o < settings.octaves; ++o)
                for (const auto& h : in)
                    if (h.note + 12 * o <= 127) out.push_back ({ h.note + 12 * o, h.vel });
            return out;
        };
        const auto up = expand (asc);
        const int n = (int) up.size();
        if (n == 0) return { -1, 0 };
        const int p = stepPos;
        Held chosen = up[0];
        switch (settings.pattern)
        {
            case ArpUp:       chosen = up[(size_t) (p % n)]; break;
            case ArpDown:     chosen = up[(size_t) (n - 1 - p % n)]; break;
            case ArpUpDown:
            {
                const int m = std::max (1, 2 * n - 2);
                int i = p % m;
                if (i >= n) i = m - i;
                chosen = up[(size_t) i];
                break;
            }
            case ArpRandom:   chosen = up[(size_t) (nextRandom() % (uint32_t) n)]; break;
            case ArpAsPlayed: { const auto seq = expand (held); chosen = seq[(size_t) (p % (int) seq.size())]; break; }
            case ArpConverge:
            {
                const int i = p % n;                          // lowest, highest, second lowest, second highest ...
                chosen = (i % 2 == 0) ? up[(size_t) (i / 2)] : up[(size_t) (n - 1 - i / 2)];
                break;
            }
            default: break;
        }
        return { chosen.note, chosen.vel };
    }

    void fireStep (int at, double timeSamples)
    {
        const Pick pk = pick();
        if (pk.note < 0) { running = false; return; }
        if (sounding >= 0) events_.push_back ({ at, false, sounding, 0 });   // legato steps: end the old note first
        events_.push_back ({ at, true, pk.note, clampInt (pk.vel, 1, 127) });
        sounding = pk.note;
        offTime = std::max (timeSamples + stepSamples * (double) settings.gate, (double) at + 1.0);
        ++stepPos;
        ++k;
    }

    uint32_t nextRandom()
    {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        return rng;
    }

    Settings settings;
    std::vector<Held> held;                // keys held down, in the order they were pressed
    std::vector<Event> events_;
    bool running = false, wasOn = false, sync = false;
    int blockLen = 0, cursor = 0, sounding = -1, stepPos = 0;
    long k = 0;                            // index of the next step
    double clock0 = 0.0, clockNext = 0.0;  // beat position at the start of the block / of the next block
    double samplesPerBeat = 22050.0, rateBeats = 0.25, stepSamples = 5512.5;
    double sampleRate_ = 48000.0;
    bool pending = false;
    int pendingAt = 0, pendingNote = -1, pendingVel = 100;
    double offTime = 0.0;                  // when the sounding note ends, in samples from the start of the block
    uint32_t rng = 2463534242u;
};
}
