// Tests for the arpeggiator on its own (no JUCE): g++ -std=c++17 -O1 -Wall Tools/ArpTest.cpp -o arptest && ./arptest
#include "../Source/Arpeggiator.h"
#include <cstdio>
#include <functional>
#include <map>
#include <string>

using lumen::Arpeggiator;
static int failures = 0;
static void check (const char* what, bool ok, const std::string& detail = "")
{
    std::printf ("  %s  %s %s\n", ok ? "OK  " : "FAIL", what, ok ? "" : detail.c_str());
    if (! ok) ++failures;
}

struct Ev { long at; bool on; int note; int vel; };
struct Script { long at; int kind; int note; int vel; };   // kind: 0 note on, 1 note off, 2 all off, 3 settings change
struct Run
{
    double sr = 48000.0, bpm = 120.0;
    bool hostPlaying = false, hasTempo = true;   // hasTempo: the host reports a tempo even when stopped
    double ppq0 = 0.0;
    std::vector<int> blockSizes { 512 };
    long total = 48000;
    std::vector<Script> script;
    Arpeggiator::Settings settings;
    std::vector<std::pair<long, Arpeggiator::Settings>> settingsAt;   // new settings from this block on
};

static std::vector<Ev> simulate (const Run& r)
{
    Arpeggiator arp;
    std::vector<Ev> out;
    long pos = 0;
    int bi = 0;
    Arpeggiator::Settings cur = r.settings;
    while (pos < r.total)
    {
        const int n = r.blockSizes[(size_t) (bi++ % (int) r.blockSizes.size())];
        for (auto& sa : r.settingsAt) if (sa.first <= pos && sa.first > pos - n) cur = sa.second;
        const double ppq = r.ppq0 + (double) pos / (r.sr * 60.0 / r.bpm);
        arp.begin (cur, r.sr, r.hasTempo ? r.bpm : 0.0, r.hostPlaying ? ppq : -1.0, r.hostPlaying, n);
        for (auto& s : r.script)
        {
            if (s.at < pos || s.at >= pos + n) continue;
            arp.advanceTo ((int) (s.at - pos));
            if (s.kind == 0) arp.noteOn (s.note, s.vel);
            else if (s.kind == 1) arp.noteOff (s.note);
            else if (s.kind == 2) arp.allNotesOff();
        }
        arp.advanceTo (n);
        arp.end();
        for (auto& e : arp.events()) out.push_back ({ pos + e.sample, e.noteOn, e.note, e.velocity });
        arp.clearEvents();
        pos += n;
    }
    std::vector<Ev> cut; for (auto& e : out) if (e.at < r.total) cut.push_back (e);   // the last block can run past `total`
    return cut;
}
static std::vector<Ev> ons (const std::vector<Ev>& v) { std::vector<Ev> o; for (auto& e : v) if (e.on) o.push_back (e); return o; }
static std::string notes (const std::vector<Ev>& v, size_t count = 99)
{
    std::string s; size_t i = 0;
    for (auto& e : ons (v)) { if (i++ >= count) break; s += std::to_string (e.note) + " "; }
    return s;
}

int main()
{
    using S = Arpeggiator::Settings;
    auto base = [] { S s; s.on = true; s.rate = 3; s.pattern = lumen::ArpUp; s.octaves = 1; s.gate = 0.5f; s.swing = 0; return s; };
    const std::vector<Script> chord { { 0, 0, 60, 100 }, { 0, 0, 64, 90 }, { 0, 0, 67, 80 } };

    std::printf ("steps, timing and gate\n");
    {
        Run r; r.settings = base(); r.script = chord; r.blockSizes = { 512 };
        auto ev = simulate (r);
        auto on = ons (ev);
        check ("first note plays at once", ! on.empty() && on[0].at == 0 && on[0].note == 60);
        bool grid = true; for (size_t i = 0; i < on.size(); ++i) if (on[i].at != (long) i * 6000) grid = false;
        check ("1/16 at 120 BPM: a step every 6000 samples, no drift across blocks", grid && on.size() == 8);
        check ("up pattern repeats C E G", notes (ev, 6) == "60 64 67 60 64 67 ", notes (ev, 6));
        check ("velocity follows each key", on[0].vel == 100 && on[1].vel == 90 && on[2].vel == 80);
        bool gate = true; size_t offs = 0;
        for (auto& e : ev) if (! e.on) { ++offs; if (e.at % 6000 != 3000) gate = false; }
        check ("gate 50%: every note ends halfway through its step", gate && offs >= 7);
    }
    {
        Run r; r.settings = base(); r.script = chord; r.blockSizes = { 37, 1, 4096, 333, 64, 1000 };
        auto on = ons (simulate (r));
        bool grid = on.size() == 8; for (size_t i = 0; i < on.size(); ++i) if (on[i].at != (long) i * 6000) grid = false;
        check ("odd block sizes give the same steps", grid);
    }
    {
        Run r; r.settings = base(); r.settings.gate = 1.0f; r.script = chord;
        auto ev = simulate (r);
        bool ok = true;
        for (size_t i = 0; i + 1 < ev.size(); ++i)
            if (ev[i].at == ev[i + 1].at && ev[i].on && ! ev[i + 1].on) ok = false;   // an off must come before the on at the same sample
        int sounding = 0, maxSounding = 0;
        for (auto& e : ev) { sounding += e.on ? 1 : -1; maxSounding = std::max (maxSounding, sounding); }
        check ("gate 100%: legato, never two arp notes at once", ok && maxSounding == 1);
    }

    std::printf ("patterns\n");
    const std::vector<Script> four { { 0, 0, 64, 100 }, { 0, 0, 60, 100 }, { 0, 0, 71, 100 }, { 0, 0, 67, 100 } };  // pressed E C B G
    for (auto [pat, expect] : std::vector<std::pair<int, std::string>> {
             { lumen::ArpUp,       "60 64 67 71 60 64 67 71 " },
             { lumen::ArpDown,     "71 67 64 60 71 67 64 60 " },
             { lumen::ArpUpDown,   "60 64 67 71 67 64 60 64 " },
             { lumen::ArpAsPlayed, "64 60 71 67 64 60 71 67 " },
             { lumen::ArpConverge, "60 71 64 67 60 71 64 67 " } })
    {
        Run r; r.settings = base(); r.settings.pattern = pat; r.script = four; r.total = 6000 * 8 + 10;
        const auto got = notes (simulate (r), 8);
        check (("pattern " + std::to_string (pat)).c_str(), got == expect, got);
    }
    {
        Run r; r.settings = base(); r.settings.octaves = 2; r.script = chord; r.total = 6000 * 6 + 10;
        const auto got = notes (simulate (r), 7);
        check ("2 octaves: C E G then the same an octave up", got == "60 64 67 72 76 79 60 ", got);
    }
    {
        Run r; r.settings = base(); r.settings.octaves = 3; r.script = { { 0, 0, 120, 100 }, { 0, 0, 125, 100 } }; r.total = 6000 * 8;
        bool ok = true; for (auto& e : ons (simulate (r))) if (e.note > 127) ok = false;
        check ("notes never go above 127", ok);
    }
    {
        Run r; r.settings = base(); r.settings.pattern = lumen::ArpRandom; r.script = chord; r.total = 6000 * 60;
        std::map<int, int> seen; bool inSet = true;
        for (auto& e : ons (simulate (r))) { ++seen[e.note]; if (e.note != 60 && e.note != 64 && e.note != 67) inSet = false; }
        check ("random only plays held notes and uses all of them", inSet && seen.size() == 3);
    }

    std::printf ("rates and swing\n");
    {
        Run r; r.settings = base(); r.settings.rate = 2; r.script = chord; r.total = 16001;   // 1/8 triplet = 16000 / 3 samples
        auto on = ons (simulate (r));
        check ("1/8 triplet: three steps per beat", on.size() >= 3 && std::abs (on[1].at - 8000) <= 1 && std::abs (on[2].at - 16000) <= 1);
    }
    {
        Run r; r.settings = base(); r.settings.swing = 1.0f; r.script = chord; r.total = 6000 * 4;
        auto on = ons (simulate (r));
        // odd steps are pushed back by half a step (3000 samples)
        check ("full swing pushes every second step back", on.size() >= 4 && on[0].at == 0 && on[1].at == 6000 + 3000 && on[2].at == 12000 && on[3].at == 18000 + 3000,
               std::to_string (on[1].at));
    }

    std::printf ("keys\n");
    {
        Run r; r.settings = base(); r.script = { { 0, 0, 60, 100 }, { 0, 0, 64, 100 }, { 9000, 1, 60, 0 }, { 9000, 1, 64, 0 } }; r.total = 30000;
        auto ev = simulate (r);
        long lastOn = 0; for (auto& e : ev) if (e.on) lastOn = e.at;
        check ("letting go of the last key ends the pattern", lastOn < 9000);
        check ("and the sounding note stops right then", ! ev.back().on && ev.back().at == 9000, std::to_string (ev.back().at));
    }
    {
        Run r; r.settings = base(); r.script = { { 0, 0, 60, 100 }, { 0, 0, 64, 100 }, { 7000, 1, 60, 0 } }; r.total = 6000 * 6;
        const auto got = notes (simulate (r), 6);
        check ("letting go of one key leaves the others playing", got == "60 64 64 64 64 64 ", got);
    }
    {
        Run r; r.settings = base(); r.script = { { 0, 0, 60, 100 }, { 0, 0, 64, 100 }, { 7000, 2, 0, 0 } }; r.total = 30000;
        auto ev = simulate (r);
        long lastOn = 0; for (auto& e : ev) if (e.on) lastOn = e.at;
        check ("all-notes-off ends everything", lastOn < 7000 && ! ev.back().on);
    }
    {
        Run r; r.settings = base(); r.script = { { 3000, 0, 60, 100 } }; r.total = 12000;
        auto on = ons (simulate (r));
        check ("a key pressed mid-block starts the pattern on that sample", ! on.empty() && on[0].at == 3000 && on.size() >= 2 && on[1].at == 9000);
    }
    {
        Run r; r.settings = base(); r.settings.on = false; r.script = chord;
        check ("switched off: produces nothing, the keys play normally", simulate (r).empty());
    }


    std::printf("new notes sound at once\n");
    {
        // host playing, grid steps at 0, 6000, 12000 ...; the key arrives between two steps
        Run r; r.settings = base(); r.hostPlaying = true; r.bpm = 120.0; r.ppq0 = 0.0; r.total = 24000;
        r.script = { { 2000, 0, 60, 100 } };
        auto on = ons (simulate (r));
        check ("first key between two steps: sounds on that sample, then back on the grid",
              on.size() >= 3 && on[0].at == 2000 && on[1].at == 6000 && on[2].at == 12000, on.empty() ? "" : std::to_string (on[0].at));
    }
    {
        Run r; r.settings = base(); r.hostPlaying = true; r.bpm = 120.0; r.ppq0 = 0.0; r.total = 24000;
        r.script = { { 5800, 0, 60, 100 } };
        auto on = ons (simulate (r));
        check ("key just before a step (under 15 ms): no double hit, the step plays it",
              on.size() >= 2 && on[0].at == 6000 && on[1].at == 12000, on.empty() ? "" : std::to_string (on[0].at));
    }
    {
        Run r; r.settings = base(); r.hostPlaying = true; r.bpm = 120.0; r.ppq0 = 0.0; r.total = 24000;
        r.script = { { 0, 0, 60, 100 }, { 8000, 0, 64, 100 } };
        auto on = ons (simulate (r));
        bool at8000 = false; for (auto& e : on) if (e.at == 8000 && e.note == 64) at8000 = true;
        bool grid = false; for (auto& e : on) if (e.at == 12000) grid = true;
        bool noFlam = true; for (size_t i = 1; i < on.size(); ++i) if (on[i].at - on[i - 1].at < 720) noFlam = false;
        check ("a key added to a running pattern sounds on that sample", at8000);
        check ("and the pattern carries on at the next grid step, with no flam", grid && noFlam);
    }
    {
        Run r; r.settings = base(); r.hostPlaying = true; r.bpm = 120.0; r.ppq0 = 0.0; r.total = 24000;
        r.script = { { 2000, 0, 60, 100 }, { 2000, 0, 64, 100 }, { 2000, 0, 67, 100 } };
        auto on = ons (simulate (r));
        int at2000 = 0; for (auto& e : on) if (e.at == 2000) ++at2000;
        check ("a chord pressed on one sample sounds as one note, not three", at2000 == 1 && on[0].note == 60, std::to_string (at2000));
    }
    {
        Run r; r.settings = base(); r.total = 12000;   // not synced (standalone): steps at 0 and 6000
        r.script = { { 0, 0, 60, 100 }, { 3000, 0, 64, 100 } };
        auto on = ons (simulate (r));
        bool at3000 = false; for (auto& e : on) if (e.at == 3000 && e.note == 64) at3000 = true;
        check ("not synced: a key added mid-step sounds at once too", at3000);
    }
    {
        Run r; r.settings = base(); r.hostPlaying = true; r.bpm = 120.0; r.ppq0 = 0.0; r.total = 24000; r.blockSizes = { 37, 1, 333, 64 };
        r.script = { { 2000, 0, 60, 100 }, { 8000, 0, 64, 100 } };
        auto on = ons (simulate (r));
        bool a = false, b = false; for (auto& e : on) { if (e.at == 2000 && e.note == 60) a = true; if (e.at == 8000 && e.note == 64) b = true; }
        check ("the same with awkward block sizes", a && b);
    }

    std::printf ("switching on and off\n");
    {
        Run r; r.settings = base(); r.settings.on = false; r.script = chord; r.total = 24000;
        auto on = base();
        r.settingsAt = { { 6000, on } };
        auto ev = simulate (r);
        // blocks are 512 samples: the new setting is picked up by the first block that starts after sample 6000 (6144)
        int offsAtSwitch = 0; long switchAt = 6144;
        for (auto& e : ev) if (! e.on && e.at == switchAt) ++offsAtSwitch;
        check ("switching on while holding keys releases the plain notes first", offsAtSwitch == 3, std::to_string (offsAtSwitch));
        bool started = false; for (auto& e : ev) if (e.on && e.at >= switchAt) started = true;
        check ("then the pattern starts by itself", started);
    }
    {
        Run r; r.settings = base(); r.script = chord; r.total = 24000;
        auto off = base(); off.on = false;
        r.settingsAt = { { 6500, off } };
        auto ev = simulate (r);
        int sounding = 0; for (auto& e : ev) sounding += e.on ? 1 : -1;
        long lastOn = 0; for (auto& e : ev) if (e.on) lastOn = e.at;
        check ("switching off stops the pattern and leaves nothing hanging", sounding == 0 && lastOn < 7000);
    }

    std::printf ("host tempo and position\n");
    {
        Run r; r.settings = base(); r.script = chord; r.hostPlaying = true; r.bpm = 120.0; r.ppq0 = 0.1; r.total = 48000 * 2;
        auto on = ons (simulate (r));
        // The first key sounds on the spot (sample 0). The pattern then follows the grid: a step every 0.25 beat = 6000 samples,
        // the first at beat 0.25 => (0.25 - 0.1) * 24000 = 3600 samples in.
        bool grid = on.size() > 10 && on[0].at == 0;
        for (size_t i = 1; i < on.size(); ++i)
            if (std::abs (on[i].at - (3600 + (long) (i - 1) * 6000)) > 1) grid = false;
        check ("the first key sounds at once, then the pattern follows the host's beat grid", grid, on.empty() ? "" : std::to_string (on[0].at));
    }
    {
        Run r; r.settings = base(); r.script = chord; r.hostPlaying = true; r.bpm = 120.0; r.ppq0 = 0.0; r.total = 48000 * 4;
        r.blockSizes = { 480, 441, 1023, 77, 2048 };
        std::vector<Ev> on; for (auto& e : ons (simulate (r))) if (e.at < r.total) on.push_back (e);
        bool exact = on.size() == 32; for (size_t i = 0; i < on.size(); ++i) if (std::abs (on[i].at - (long) i * 6000) > 1) exact = false;
        check ("long run with awkward block sizes: no skipped or doubled steps", exact, std::to_string (on.size()));
    }
    {
        Run r; r.settings = base(); r.settings.rate = 3; r.script = chord; r.bpm = 90.0; r.hostPlaying = true; r.ppq0 = 0.0; r.total = 48000;
        auto on = ons (simulate (r));
        check ("follows the host tempo (90 BPM: 8000 samples per 1/16)", on.size() >= 3 && std::abs (on[1].at - 8000) <= 1 && std::abs (on[2].at - 16000) <= 1);
    }
    {
        Run r; r.settings = base(); r.script = chord; r.total = 48000; r.hasTempo = false;   // no host tempo
        auto on = ons (simulate (r));
        const long expect = (long) (48000.0 * 60.0 / 140.0 * 0.25);
        check ("with no host tempo (standalone) it uses 140 BPM", on.size() >= 3 && std::abs (on[1].at - expect) <= 1);
    }
    {
        Run r; r.settings = base(); r.script = chord; r.total = 48000;
        auto a = notes (simulate (r)); auto b = notes (simulate (r));
        check ("same input gives the same output", a == b);
    }

    std::printf ("%s (%d failure%s)\n", failures == 0 ? "ALL ARP CHECKS PASSED" : "ARP CHECKS FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
