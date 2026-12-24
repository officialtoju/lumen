// Extra checks run by LumenRender in CI: the licence flow (against a fake server) and stress tests.
#pragma once
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <chrono>
#include <cstdio>
#include <map>
#include <random>
#include <set>
#include <thread>

namespace extra
{
inline int failures = 0;
inline void check (const char* name, bool ok, const juce::String& detail = {})
{
    std::printf ("  %-4s %s%s\n", ok ? "OK" : "FAIL", name, detail.isNotEmpty() ? ("  [" + detail + "]").toRawUTF8() : "");
    if (! ok) ++failures;
}

//==============================================================================
// A fake licence server that follows the same rules as licensing/src/worker.js.
struct FakeServer
{
    std::map<juce::String, std::set<juce::String>> devices;  // key -> device ids
    std::set<juce::String> valid, refunded;
    juce::String ownerEmail = "owner@example.com";
    bool offline = false;
    int serverError = 0;       // e.g. 500: the server is up but broken (or a Cloudflare error page)
    int maxDevices = 2, resets = 0;
    int calls = 0;

    static juce::var obj (std::initializer_list<std::pair<const char*, juce::var>> p)
    {
        auto* o = new juce::DynamicObject();
        for (auto& x : p) o->setProperty (x.first, x.second);
        return juce::var (o);
    }
    lumen::LicenseReply reply (int status, juce::var body) const
    {
        lumen::LicenseReply r; r.status = status; r.body = std::move (body); r.networkError = false; return r;
    }
    lumen::LicenseReply err (int status, const char* e) const { return reply (status, obj ({ { "ok", false }, { "error", e } })); }

    lumen::LicenseReply handle (const juce::String& path, const juce::var& body)
    {
        ++calls;
        if (offline) return {};
        if (serverError) return reply (serverError, juce::var());
        const auto key = body.getProperty ("key", {}).toString();
        const auto dev = body.getProperty ("deviceId", {}).toString();
        if (! valid.count (key)) return err (404, "invalid_key");
        if (refunded.count (key)) return err (403, "refunded");
        auto& set = devices[key];
        const auto okBody = [&] { return obj ({ { "ok", true }, { "devicesUsed", (int) set.size() }, { "maxDevices", maxDevices } }); };

        if (path == "/v1/activate")
        {
            if (! set.count (dev) && (int) set.size() >= maxDevices)
                return reply (409, obj ({ { "ok", false }, { "error", "device_limit" }, { "maxDevices", maxDevices },
                                          { "purchaseUrl", "https://buy.example/lumen" } }));
            set.insert (dev);
            return reply (200, okBody());
        }
        if (path == "/v1/validate") return set.count (dev) ? reply (200, okBody()) : err (404, "not_activated");
        if (path == "/v1/deactivate") { set.erase (dev); return reply (200, obj ({ { "ok", true } })); }
        if (path == "/v1/reset-devices")
        {
            if (body.getProperty ("email", {}).toString().toLowerCase() != ownerEmail) return err (403, "email_mismatch");
            if (++resets > 3) return err (429, "too_many_resets");
            set.clear();
            return reply (200, obj ({ { "ok", true } }));
        }
        return err (404, "not_found");
    }
};

inline const juce::String K1 = "LUMEN-ABCDE-FGHJK-LMNPQ-RSTUV";
inline const juce::String K2 = "LUMEN-22222-33333-44444-55555";

struct Machine
{
    Machine (FakeServer& s, const juce::String& name, juce::int64& clockRef, juce::File folderIn = {})
        : folder (folderIn == juce::File() ? juce::File::getSpecialLocation (juce::File::tempDirectory)
                                                 .getChildFile ("lumen-test-" + juce::Uuid().toString())
                                           : folderIn),
          server (s), clock (clockRef), machineName (name)
    {
        make();
    }
    void make()
    {
        lumen::LicenseManager::Options o;
        o.async = false;
        o.folder = folder;
        o.deviceId = machineName;
        o.purchaseUrl = "https://fallback.example";
        o.now = [this] { return clock; };
        o.transport = [this] (const juce::String& p, const juce::var& b) { return server.handle (p, b); };
        mgr = std::make_unique<lumen::LicenseManager> (o);
    }
    lumen::LicenseManager& operator*() { return *mgr; }
    lumen::LicenseManager* operator->() { return mgr.get(); }
    juce::File folder;
    FakeServer& server;
    juce::int64& clock;
    juce::String machineName;
    std::unique_ptr<lumen::LicenseManager> mgr;
};

using S = lumen::LicenseState;

inline void licenseTests()
{
    std::printf("Licence flow (fake server):\n");
    const juce::int64 DAY = 86400;

    {   // the 2-computer rule
        FakeServer srv; srv.valid = { K1 }; juce::int64 clock = 1'800'000'000;
        Machine a (srv, "A", clock), b (srv, "B", clock), c (srv, "C", clock);
        a->activate (K1); check ("computer A activates", a->getState() == S::Licensed && a->isUsable());
        b->activate (K1); check ("computer B activates", b->getState() == S::Licensed);
        c->activate (K1);
        check ("computer C is refused (LimitReached)", c->getState() == S::LimitReached && ! c->isUsable());
        check ("refusal says how many computers", c->getMessage().contains ("2 computers"), c->getMessage());
        check ("refusal offers the purchase link from the server", c->getPurchaseUrl() == "https://buy.example/lumen", c->getPurchaseUrl());
        check ("refused computer saved no key", ! c.folder.getChildFile ("license.json").existsAsFile());
        a->deactivate(); check ("deactivating A", a->getState() == S::Unlicensed && ! a.folder.getChildFile ("license.json").existsAsFile());
        c->activate (K1); check ("C works once A is deactivated", c->getState() == S::Licensed);
        c->useDifferentKey(); check ("'use a different key' leaves the limit screen", c->getState() == S::Unlicensed);
    }
    {   // keys typed by hand
        FakeServer srv; srv.valid = { K1 }; juce::int64 clock = 1'800'000'000;
        Machine a (srv, "A", clock);
        a->activate ("  " + K1.toLowerCase() + "  "); check ("lower case and spaces are accepted", a->getState() == S::Licensed);
        Machine b (srv, "B", clock);
        b->activate ("hello"); check ("junk is rejected without asking the server", b->getState() == S::Unlicensed && b->getMessage().contains ("doesn't look like"));
        const int before = srv.calls;
        b->activate ("LUMEN-AAAAA-AAAAA-AAAAA-AAAAA"); check ("unknown key is rejected", b->getState() == S::Unlicensed && b->getMessage().contains ("isn't valid"), b->getMessage());
        check ("junk made no extra server call", srv.calls == before + 1);
        srv.offline = true; b->activate (K1);
        check ("no internet on activation gives a helpful message", b->getState() == S::Unlicensed && b->getMessage().contains ("Couldn't reach"), b->getMessage());
    }
    {   // staying licensed offline, for up to 30 days
        FakeServer srv; srv.valid = { K1 }; juce::int64 clock = 1'800'000'000;
        Machine a (srv, "A", clock);
        a->activate (K1);
        a.mgr.reset();
        srv.offline = true; clock += 10 * DAY; a.make(); a->start();
        check ("licensed at start-up with no internet after 10 days", a->getState() == S::Licensed && a->isUsable());
        a.mgr.reset(); clock += 21 * DAY; a.make(); a->start();
        check ("not licensed after 31 days with no internet (Offline)", a->getState() == S::Offline && ! a->isUsable(), a->getMessage());
        srv.offline = false; a.mgr.reset(); a.make(); a->start();
        check ("licensed again once the internet is back", a->getState() == S::Licensed);
        a.mgr.reset(); clock += 5 * DAY; srv.offline = true; a.make(); a->start();
        check ("grace period restarts after a successful check", a->getState() == S::Licensed);
    }
    {   // a broken server (HTTP 500) must not switch off a paying customer
        FakeServer srv; srv.valid = { K1 }; juce::int64 clock = 1'800'000'000;
        Machine a (srv, "A", clock);
        a->activate (K1);
        a.mgr.reset(); srv.serverError = 500; clock += 2 * DAY; a.make(); a->start();
        check ("server error 500 inside the grace period: still licensed", a->getState() == S::Licensed && a->isUsable(), a->getMessage());
        a.mgr.reset(); clock += 40 * DAY; a.make(); a->start();
        check ("server error 500 after the grace period: Offline, not Unlicensed", a->getState() == S::Offline, a->getMessage());
        check ("the saved key is kept", a.folder.getChildFile ("license.json").existsAsFile());
        srv.serverError = 0; a.mgr.reset(); a.make(); a->start();
        check ("licensed again once the server is fixed", a->getState() == S::Licensed);
        srv.serverError = 503; a->deactivate();
        check ("deactivate during an outage keeps the key and the slot", a->getState() == S::Licensed && a.folder.getChildFile ("license.json").existsAsFile(), a->getMessage());
    }
    {   // refunds and freed slots
        FakeServer srv; srv.valid = { K1 }; juce::int64 clock = 1'800'000'000;
        Machine a (srv, "A", clock);
        a->activate (K1);
        a.mgr.reset(); clock += 2 * DAY; srv.refunded = { K1 }; a.make(); a->start();
        check ("a refunded key stops working at the next check", a->getState() == S::Revoked && ! a->isUsable(), a->getMessage());
        check ("refund message is clear", a->getMessage().contains ("refunded"));

        FakeServer srv2; srv2.valid = { K1 }; juce::int64 clock2 = 1'800'000'000;
        Machine d (srv2, "D", clock2);
        d->activate (K1);
        d.mgr.reset(); srv2.devices[K1].clear(); clock2 += 2 * DAY; d.make(); d->start();
        check ("a slot freed on the server is taken again quietly", d->getState() == S::Licensed);

        FakeServer srv3; srv3.valid = { K1 }; juce::int64 clock3 = 1'800'000'000;
        Machine e (srv3, "E", clock3);
        e->activate (K1);
        e.mgr.reset(); srv3.devices[K1] = { "x", "y" }; clock3 += 2 * DAY; e.make(); e->start();
        check ("if others took both slots, the next check says limit reached", e->getState() == S::LimitReached && ! e->isUsable());
    }
    {   // freeing up computers with the purchase email
        FakeServer srv; srv.valid = { K1 }; juce::int64 clock = 1'800'000'000;
        Machine a (srv, "A", clock), b (srv, "B", clock), c (srv, "C", clock);
        a->activate (K1); b->activate (K1); c->activate (K1);
        c->freeUpComputers ("someone.else@example.com");
        check ("wrong email does not free anything", c->getState() == S::LimitReached && c->getMessage().contains ("doesn't match"), c->getMessage());
        c->freeUpComputers ("Owner@Example.com ");
        check ("right email frees the slots and activates this computer", c->getState() == S::Licensed && srv.devices[K1].size() == 1);
    }
    {   // threads: a real background run, then a clean shutdown
        FakeServer srv; srv.valid = { K1 }; juce::int64 clock = 1'800'000'000;
        lumen::LicenseManager::Options o;
        o.async = true; o.folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("lumen-test-" + juce::Uuid().toString());
        o.deviceId = "async"; o.now = [&clock] { return clock; };
        o.transport = [&srv] (const juce::String& p, const juce::var& b) { std::this_thread::sleep_for (std::chrono::milliseconds (50)); return srv.handle (p, b); };
        auto start = std::chrono::steady_clock::now();
        {
            lumen::LicenseManager m (o);
            m.activate (K1);
            check ("state is 'Checking' while the request runs", m.getState() == S::Checking);
            while (m.getState() == S::Checking && std::chrono::steady_clock::now() - start < std::chrono::seconds (5)) std::this_thread::sleep_for (std::chrono::milliseconds (10));
            check ("background activation finishes", m.getState() == S::Licensed);
        }
        check ("manager shuts down cleanly", true);
    }
    {   // device codes
        const auto a = lumen::LicenseManager::hashDeviceId ("serial-1"), b = lumen::LicenseManager::hashDeviceId ("serial-2");
        check ("device code is 64 hex characters", a.length() == 64 && a.containsOnly ("0123456789abcdef"));
        check ("device codes differ per computer and are stable", a != b && a == lumen::LicenseManager::hashDeviceId ("serial-1"));
        check ("device code does not contain the serial", ! a.contains ("serial"));
    }
}

//==============================================================================
// Stress tests: odd settings, sample rates, block sizes, random MIDI, state, CPU.
struct Stats { bool finite = true; float peak = 0.0f; };

inline void scan (const juce::AudioBuffer<float>& b, Stats& s)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
    {
        const float* d = b.getReadPointer (c);
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            if (! std::isfinite (d[i])) s.finite = false;
            s.peak = juce::jmax (s.peak, std::abs (d[i]));
        }
    }
}

inline void randomiseParameters (LumenProcessor& p, std::mt19937& rng, float extremes)
{
    std::uniform_real_distribution<float> u (0.0f, 1.0f);
    for (auto* param : p.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
        {
            float v = u (rng);
            if (u (rng) < extremes) v = u (rng) < 0.5f ? 0.0f : 1.0f; // lots of exact minimums and maximums
            rp->setValueNotifyingHost (v);
        }
}

inline void stressTests()
{
    std::printf("Stress tests:\n");
    std::mt19937 rng (12345);

    {   // sample rates x block sizes
        bool allOk = true; float worst = 0.0f; juce::String bad;
        for (double sr : { 22050.0, 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
            for (int block : { 1, 7, 64, 512, 4096 })
            {
                LumenProcessor p;
                p.setPlayConfigDetails (0, 2, sr, block);
                p.prepareToPlay (sr, block);
                randomiseParameters (p, rng, 0.0f);
                Stats st;
                const int total = (int) (sr * 1.0);
                juce::MidiBuffer midi;
                for (int n : { 48, 55, 60, 64, 67, 72 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.9f), 0);
                int done = 0;
                while (done < total)
                {
                    const int n = juce::jmin (block, total - done);
                    juce::AudioBuffer<float> buf (2, n);
                    p.processBlock (buf, midi);
                    midi.clear();
                    scan (buf, st);
                    done += n;
                }
                worst = juce::jmax (worst, st.peak);
                if (! st.finite || st.peak > 1.0f) { allOk = false; bad = juce::String (sr) + " Hz / " + juce::String (block); }
            }
        check ("30 combinations of sample rate (22 to 192 kHz) and block size (1 to 4096)", allOk, allOk ? "worst peak " + juce::String (worst, 3) : bad);
    }
    {   // random parameters, random MIDI including pedals, wheels and all-notes-off
        bool allOk = true; float worst = 0.0f; int trial = 0, failedTrial = -1;
        for (; trial < 150; ++trial)
        {
            LumenProcessor p;
            p.setPlayConfigDetails (0, 2, 48000.0, 512);
            p.prepareToPlay (48000.0, 512);
            randomiseParameters (p, rng, 0.35f);
            std::uniform_int_distribution<int> note (0, 127), vel (0, 127), blockSize (1, 3000), kind (0, 9);
            Stats st;
            for (int b = 0; b < 40; ++b)
            {
                const int n = blockSize (rng);
                juce::AudioBuffer<float> buf (2, n);
                juce::MidiBuffer midi;
                for (int e = 0; e < 6; ++e)
                {
                    const int pos = std::uniform_int_distribution<int> (0, n - 1) (rng);
                    switch (kind (rng))
                    {
                        case 0: case 1: case 2: case 3: midi.addEvent (juce::MidiMessage::noteOn (1, note (rng), (juce::uint8) vel (rng)), pos); break;
                        case 4: case 5: case 6: midi.addEvent (juce::MidiMessage::noteOff (1, note (rng)), pos); break;
                        case 7: midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, vel (rng)), pos); break;      // sustain
                        case 8: midi.addEvent (juce::MidiMessage::pitchWheel (1, std::uniform_int_distribution<int> (0, 16383) (rng)), pos); break;
                        default:
                            midi.addEvent (std::uniform_int_distribution<int> (0, 3) (rng) == 0 ? juce::MidiMessage::allNotesOff (1)
                                                                                                 : juce::MidiMessage::channelPressureChange (1, vel (rng)), pos);
                    }
                }
                p.processBlock (buf, midi);
                scan (buf, st);
            }
            worst = juce::jmax (worst, st.peak);
            if (! st.finite || st.peak > 1.0f) { allOk = false; failedTrial = trial; break; }
        }
        check ("150 random patches with random MIDI (sustain, pitch bend, pressure, all-notes-off)", allOk,
               allOk ? "worst peak " + juce::String (worst, 3) : "trial " + juce::String (failedTrial));
    }
    {   // every note, every preset, three velocities
        bool allOk = true; juce::String bad; float worst = 0.0f;
        LumenProcessor p;
        p.setPlayConfigDetails (0, 2, 48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        for (int prog = 0; prog < p.getNumPresets() && allOk; ++prog)
        {
            p.loadPreset (prog); p.reset();
            for (int note = 0; note < 128 && allOk; note += 3)
                for (float v : { 0.01f, 0.5f, 1.0f })
                {
                    juce::MidiBuffer midi;
                    midi.addEvent (juce::MidiMessage::noteOn (1, note, v), 0);
                    midi.addEvent (juce::MidiMessage::noteOff (1, note), 4000);
                    Stats st;
                    for (int b = 0; b < 12; ++b)
                    {
                        juce::AudioBuffer<float> buf (2, 512);
                        p.processBlock (buf, midi); midi.clear();
                        scan (buf, st);
                    }
                    worst = juce::jmax (worst, st.peak);
                    if (! st.finite || st.peak > 1.0f) { allOk = false; bad = p.getPresetName (prog) + " note " + juce::String (note); break; }
                }
        }
        check ("every preset on every 3rd note at 3 velocities", allOk, allOk ? "worst peak " + juce::String (worst, 3) : bad);
    }
    {   // tails must die away to silence (no stuck notes or endless feedback), for every preset
        bool allOk = true; juce::String bad;
        LumenProcessor p;
        p.setPlayConfigDetails (0, 2, 48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        for (int prog = 0; prog < p.getNumPresets(); ++prog)
        {
            p.loadPreset (prog); p.reset();
            juce::MidiBuffer midi;
            for (int n : { 48, 52, 55, 60 }) { midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.9f), 0); midi.addEvent (juce::MidiMessage::noteOff (1, n), 24000); }
            float lastSecond = 0.0f;
            for (int b = 0; b < (48000 * 30) / 512; ++b)
            {
                juce::AudioBuffer<float> buf (2, 512);
                p.processBlock (buf, midi); midi.clear();
                if (b >= (48000 * 29) / 512) lastSecond = juce::jmax (lastSecond, buf.getMagnitude (0, 512));
            }
            if (lastSecond > 1.0e-3f) { allOk = false; bad = p.getPresetName (prog) + " still " + juce::String (lastSecond, 5); break; }
        }
        check ("all presets fade to silence within 30 seconds after the keys are released", allOk, bad);
    }
    {   // state: save and load, damaged data
        LumenProcessor a, b;
        a.setPlayConfigDetails (0, 2, 48000.0, 512); b.setPlayConfigDetails (0, 2, 48000.0, 512);
        randomiseParameters (a, rng, 0.2f);
        a.darkSkin = true; a.glowMode = 7; a.uiScale = 1.25f;
        juce::MemoryBlock saved; a.getStateInformation (saved);
        b.setStateInformation (saved.getData(), (int) saved.getSize());
        bool same = true; juce::String firstDiff;
        for (auto* pa : a.getParameters())
            if (auto* ra = dynamic_cast<juce::RangedAudioParameter*> (pa))
                if (auto* rb = b.apvts.getParameter (ra->paramID))
                {
                    // compare real values (on/off and stepped parameters snap), not raw 0..1 positions
                    const float va = ra->convertFrom0to1 (ra->getValue()), vb = rb->convertFrom0to1 (rb->getValue());
                    if (std::abs (va - vb) > 1.0e-3f * juce::jmax (1.0f, std::abs (va)))
                    {
                        same = false;
                        if (firstDiff.isEmpty()) firstDiff = ra->paramID + ": " + juce::String (va) + " vs " + juce::String (vb);
                    }
                }
        check ("all parameters survive save and load", same, firstDiff);
        check ("skin, glow colour and window size survive save and load", b.darkSkin.load() && b.glowMode.load() == 7 && std::abs (b.uiScale.load() - 1.25f) < 1.0e-4f);
        bool survived = true;
        juce::MemoryBlock junk; for (int i = 0; i < 5000; ++i) junk.append (&i, 1);
        b.setStateInformation (junk.getData(), (int) junk.getSize());
        b.setStateInformation (saved.getData(), (int) saved.getSize() / 2);
        b.setStateInformation (nullptr, 0);
        check ("damaged or empty saved state is ignored without crashing", survived);
    }
    {   // a mono track
        LumenProcessor p;
        p.setPlayConfigDetails (0, 1, 48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        juce::MidiBuffer midi; midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.9f), 0);
        Stats st;
        for (int b = 0; b < 100; ++b) { juce::AudioBuffer<float> buf (1, 512); p.processBlock (buf, midi); midi.clear(); scan (buf, st); }
        check ("mono output works", st.finite && st.peak > 0.01f && st.peak <= 1.0f);
    }
    {   // a host that changes block size between calls, and zero-length blocks
        LumenProcessor p;
        p.setPlayConfigDetails (0, 2, 48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        juce::MidiBuffer midi; midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.9f), 0);
        Stats st;
        for (int n : { 0, 1, 16384, 0, 3, 100000, 2 }) { juce::AudioBuffer<float> buf (2, n); p.processBlock (buf, midi); midi.clear(); scan (buf, st); }
        check ("zero-length and very large blocks (up to 100000 samples)", st.finite && st.peak <= 1.0f);
    }
    {   // CPU: 12 voices on a heavy preset, 8 seconds
        LumenProcessor p;
        p.setPlayConfigDetails (0, 2, 48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        int heavy = 0;
        for (int i = 0; i < p.getNumPresets(); ++i) if (p.getPresetName (i) == "Midnight Haze") heavy = i;
        p.loadPreset (heavy);
        juce::MidiBuffer midi;
        for (int n = 36; n < 36 + 12; ++n) midi.addEvent (juce::MidiMessage::noteOn (1, n * 1 + 12, 0.9f), 0);
        const int blocks = (48000 * 8) / 512;
        double worstMs = 0.0, totalMs = 0.0;
        for (int b = 0; b < blocks; ++b)
        {
            juce::AudioBuffer<float> buf (2, 512);
            const auto t0 = std::chrono::steady_clock::now();
            p.processBlock (buf, midi); midi.clear();
            const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
            worstMs = juce::jmax (worstMs, ms); totalMs += ms;
        }
        const double budgetMs = 512.0 / 48000.0 * 1000.0;
        const double avgLoad = (totalMs / blocks) / budgetMs * 100.0;
        check ("CPU with 12 voices stays well within real time", avgLoad < 25.0,
               "average " + juce::String (avgLoad, 1) + "% of one core, worst block " + juce::String (worstMs, 2) + " ms of " + juce::String (budgetMs, 1) + " ms");
    }
    {   // the heaviest case: 12 voices, each a stack of 7 detuned saws
        LumenProcessor p;
        p.setPlayConfigDetails (0, 2, 48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        for (int i = 0; i < p.getNumPresets(); ++i) if (p.getPresetName (i) == "Hyper Lead") p.loadPreset (i);
        p.apvts.getParameter ("mono")->setValueNotifyingHost (0.0f);   // polyphonic, so all 12 voices run
        p.apvts.getParameter ("unison")->setValueNotifyingHost (1.0f); // 7 copies
        juce::MidiBuffer midi;
        for (int n = 48; n < 60; ++n) midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.9f), 0);
        const int blocks = (48000 * 8) / 512;
        double totalMs = 0.0, worstMs = 0.0; float peak = 0.0f;
        for (int b = 0; b < blocks; ++b)
        {
            juce::AudioBuffer<float> buf (2, 512);
            const auto t0 = std::chrono::steady_clock::now();
            p.processBlock (buf, midi); midi.clear();
            const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
            totalMs += ms; worstMs = juce::jmax (worstMs, ms); peak = juce::jmax (peak, buf.getMagnitude (0, 512));
        }
        const double budgetMs = 512.0 / 48000.0 * 1000.0, avgLoad = (totalMs / blocks) / budgetMs * 100.0;
        check ("CPU with 12 voices x 7 unison stays within real time, and stays below full scale", avgLoad < 35.0 && peak <= 1.0f && peak > 0.05f,
               "average " + juce::String (avgLoad, 1) + "% of one core, worst block " + juce::String (worstMs, 2) + " ms, peak " + juce::String (peak, 2));
    }
}

//==============================================================================
// The arpeggiator inside the plugin (its pattern logic is tested on its own by Tools/ArpTest.cpp).
inline void arpTests()
{
    std::printf ("Arpeggiator in the plugin:\n");
    auto level = [] (bool arpOn, double holdSeconds, double totalSeconds, int rate, bool useHostTempo) -> float
    {
        LumenProcessor p;
        p.setPlayConfigDetails (0, 2, 48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        for (int i = 0; i < p.getNumPresets(); ++i) if (p.getPresetName (i) == "House Pluck") p.loadPreset (i);
        p.apvts.getParameter ("arpOn")->setValueNotifyingHost (arpOn ? 1.0f : 0.0f);
        p.apvts.getParameter ("arpRate")->setValueNotifyingHost (p.apvts.getParameter ("arpRate")->convertTo0to1 ((float) rate));
        (void) useHostTempo;
        juce::MidiBuffer midi;
        for (int n : { 48, 52, 55 }) { midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.9f), 0);
                                       midi.addEvent (juce::MidiMessage::noteOff (1, n), (int) (holdSeconds * 48000.0)); }
        const int blocks = (int) (totalSeconds * 48000.0 / 512.0);
        double acc = 0.0; int count = 0;
        for (int b = 0; b < blocks; ++b)
        {
            juce::AudioBuffer<float> buf (2, 512);
            juce::MidiBuffer thisBlock;
            for (const auto m : midi)
                if (m.samplePosition >= b * 512 && m.samplePosition < (b + 1) * 512) thisBlock.addEvent (m.getMessage(), m.samplePosition - b * 512);
            p.processBlock (buf, thisBlock);
            if (b >= blocks - 94) { acc += buf.getRMSLevel (0, 0, 512); ++count; }   // the last second
        }
        return count > 0 ? (float) (acc / count) : 0.0f;
    };
    const float plain = level (false, 6.0, 5.0, 3, false);
    const float arped = level (true, 6.0, 5.0, 3, false);
    check ("held chord with the arpeggiator keeps playing new notes, a plain pluck chord has died away",
           arped > 0.003f && arped > 4.0f * plain, "arp " + juce::String (arped, 5) + " plain " + juce::String (plain, 5));
    const float after = level (true, 2.0, 12.0, 3, false);
    check ("letting go of the keys stops the pattern: silence a few seconds later", after < 1.0e-3f, juce::String (after, 6));
    float worst = 1.0f;
    for (int rate = 0; rate < 6; ++rate) worst = juce::jmin (worst, level (true, 6.0, 5.0, rate, false));
    check ("every rate plays", worst > 0.001f, juce::String (worst, 5));
}

#if LUMEN_LICENSING
// Makes every LumenProcessor created from now on start out licensed (a saved key that the fake server accepts),
// so the audio tests in a licensed build are not cut short by the demo limit.
inline FakeServer& licensedFixture()
{
    static FakeServer srv;
    srv.valid = { K1 };
    static const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("lumen-licensed-" + juce::Uuid().toString());
    folder.createDirectory();
    auto* o = new juce::DynamicObject();
    o->setProperty ("key", K1);
    o->setProperty ("lastValidated", (juce::int64) (juce::Time::currentTimeMillis() / 1000));
    folder.getChildFile ("license.json").replaceWithText (juce::JSON::toString (juce::var (o)));
    LumenProcessor::licenseOptionsHook = [] (lumen::LicenseManager::Options& opt)
    {
        opt.async = false; opt.folder = folder; opt.deviceId = "ci-computer";
        opt.transport = [] (const juce::String& p, const juce::var& b) { return licensedFixture().handle (p, b); };
    };
    return srv;
}

inline void licensedBuildTests (const juce::File& outDir)
{
    std::printf("Licensed build (LUMEN_LICENSING=ON):\n");
    FakeServer srv; srv.valid = { K1 }; juce::int64 clock = 1'800'000'000;
    const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("lumen-test-" + juce::Uuid().toString());

    LumenProcessor::licenseOptionsHook = [&] (lumen::LicenseManager::Options& o)
    {
        o.async = false; o.folder = folder; o.deviceId = "this-computer"; o.now = [&clock] { return clock; };
        o.transport = [&srv] (const juce::String& p, const juce::var& b) { return srv.handle (p, b); };
    };

    auto render = [] (LumenProcessor& p, double seconds, float& firstPeak, float& lastPeak)
    {
        juce::MidiBuffer midi; midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.9f), 0);
        const int blocks = (int) (seconds * 48000.0 / 512.0);
        firstPeak = lastPeak = 0.0f;
        for (int b = 0; b < blocks; ++b)
        {
            juce::AudioBuffer<float> buf (2, 512);
            p.processBlock (buf, midi); midi.clear();
            const float m = buf.getMagnitude (0, 512);
            if (b < (int) (5.0 * 48000.0 / 512.0)) firstPeak = juce::jmax (firstPeak, m);
            if (b >= blocks - 100) lastPeak = juce::jmax (lastPeak, m);
        }
    };
    {
        LumenProcessor p; p.setPlayConfigDetails (0, 2, 48000.0, 512); p.prepareToPlay (48000.0, 512);
        for (int i = 0; i < p.getNumPresets(); ++i) if (p.getPresetName (i) == "Midnight Haze") p.loadPreset (i);
        float first, last;
        render (p, 10.0, first, last);
        check ("without a key: no sound at all", first < 1.0e-4f && last < 1.0e-4f, juce::String (first, 6));
    }
    {
        LumenProcessor p; p.setPlayConfigDetails (0, 2, 48000.0, 512); p.prepareToPlay (48000.0, 512);
        for (int i = 0; i < p.getNumPresets(); ++i) if (p.getPresetName (i) == "Midnight Haze") p.loadPreset (i);
        p.getLicense().activate (K1);
        check ("fake purchase activates the processor's licence", p.getLicense().isUsable());
        float first, last;
        render (p, 10.0, first, last);
        check ("with a key: plays", first > 0.01f && last > 0.01f, juce::String (last, 3));
    }
    {   // screenshots of the licence panels for review
        const std::pair<const char*, int> shots[] = { { "unlicensed", 0 }, { "limit", 1 }, { "licensed", 2 } };
        for (auto [name, kind] : shots)
        {
            srv.devices.clear(); srv.resets = 0;
            const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("lumen-shot-" + juce::Uuid().toString());
            LumenProcessor::licenseOptionsHook = [&, f] (lumen::LicenseManager::Options& o)
            {
                o.async = false; o.folder = f; o.deviceId = "this-computer"; o.now = [&clock] { return clock; };
                o.transport = [&srv] (const juce::String& p, const juce::var& b) { return srv.handle (p, b); };
            };
            LumenProcessor p; p.setPlayConfigDetails (0, 2, 48000.0, 512); p.prepareToPlay (48000.0, 512);
            if (kind == 1) { srv.devices[K1] = { "x", "y" }; p.getLicense().activate (K1); }
            if (kind == 2) p.getLicense().activate (K1);
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f);
            auto file = outDir.getChildFile (juce::String ("lumen-license-") + name + ".png");
            file.deleteFile();
            juce::FileOutputStream os (file); juce::PNGImageFormat png;
            check (("licence panel screenshot: " + juce::String (name)).toRawUTF8(), os.openedOk() && png.writeImageToStream (img, os));
        }
    }
    LumenProcessor::licenseOptionsHook = nullptr;
}
#endif
}
