// Headless check run in CI:
//  1. a freshly loaded plugin must be silent, even when the host sends blocks far larger than it
//     announced in prepareToPlay (FL Studio does this) or odd sizes;
//  2. every preset must render a finite, audible, non-clipping phrase. Each one is saved as a WAV demo.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "ExtraTests.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstdio>

namespace
{
struct Event { int time; juce::MidiMessage msg; };

std::vector<Event> phraseFor (const juce::String& category, double sr)
{
    std::vector<Event> ev;
    auto t = [sr] (double sec) { return (int) (sec * sr); };
    auto note = [&] (int n, double on, double off, float vel)
    {
        ev.push_back ({ t (on),  juce::MidiMessage::noteOn (1, n, vel) });
        ev.push_back ({ t (off), juce::MidiMessage::noteOff (1, n) });
    };

    if (category == "Leads" || category == "Bass")
    {
        // overlapping notes so mono/legato glide is exercised
        const int base = category == "Bass" ? 29 : 72;
        const int mel[] = { 0, 3, 5, 7, 5, 3, 0, -2 };
        for (int i = 0; i < 8; ++i)
            note (base + mel[i], 0.6 * i, 0.6 * i + 0.7, 0.7f + 0.03f * (float) (i % 4));
    }
    else
    {
        const int chords[3][5] = { { 53, 56, 60, 63, 67 }, { 49, 53, 56, 60, 63 }, { 46, 53, 58, 61, 65 } };
        for (int c = 0; c < 3; ++c)
            for (int k = 0; k < 5; ++k)
                note (chords[c][k], 1.9 * c + 0.01 * k, 1.9 * c + 1.7, 0.6f + 0.07f * (float) k);
    }
    std::sort (ev.begin(), ev.end(), [] (const Event& a, const Event& b) { return a.time < b.time; });
    return ev;
}
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;

   #if LUMEN_TRIAL
    // The free trial build: check what it offers and take a picture of its window.
    if (argc > 1 && juce::String (argv[1]) == "trial")
    {
        auto outDir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 2 ? argv[2] : "trial-check");
        outDir.createDirectory();
        int bad = 0;
        const auto& ps = lumen::getFactoryPresets();
        std::map<juce::String, int> perCategory;
        for (const auto& p : ps) ++perCategory[p.category];
        std::printf ("trial presets: %d\n", (int) ps.size());
        for (const auto& cat : lumen::getPresetCategories())
        {
            if (cat == "All") continue;
            std::printf ("  %-6s %d\n", cat.toRawUTF8(), perCategory[cat]);
            if (perCategory[cat] < 2 || perCategory[cat] > 3) { std::printf ("  FAIL  %s should have 2 or 3 presets\n", cat.toRawUTF8()); ++bad; }
        }
        LumenProcessor p;
        p.setPlayConfigDetails (0, 2, 48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        p.loadPreset (0);
        p.darkSkin = true; p.glowMode = 0;
        std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
        auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);
        auto shot = outDir.getChildFile ("lumen-trial-ui.png");
        shot.deleteFile();
        juce::FileOutputStream os (shot);
        juce::PNGImageFormat png;
        if (! (os.openedOk() && png.writeImageToStream (image, os))) ++bad;
        std::printf ("%s\n", bad == 0 ? "TRIAL CHECKS PASSED" : "TRIAL CHECKS FAILED");
        return bad == 0 ? 0 : 1;
    }
   #endif

    const double sr = 48000.0;
    const int announced = 512;
    const int hostSizes[] = { 512, 1024, 4096, 37, 2048, 8192, 1, 333 };
    int failures = 0;

    auto outDir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "demos");
    outDir.createDirectory();

   #if LUMEN_LICENSING
    extra::licensedFixture(); // processors below start out licensed, so the audio tests aren't cut short by the demo limit
   #endif

    // ---- 1. silence on load
    {
        LumenProcessor proc;
        proc.setPlayConfigDetails (0, 2, sr, announced);
        proc.prepareToPlay (sr, announced);
        float peak = 0.0f;
        for (int b = 0; b < 400; ++b)
        {
            const int n = hostSizes[b % 8];
            juce::AudioBuffer<float> buf (2, n);
            for (int c = 0; c < 2; ++c) juce::FloatVectorOperations::fill (buf.getWritePointer (c), 0.5f, n); // garbage in
            juce::MidiBuffer midi;
            proc.processBlock (buf, midi);
            peak = juce::jmax (peak, buf.getMagnitude (0, n));
        }
        std::printf ("idle after load (blocks up to 8192, announced %d): peak %.9f  %s\n",
                     announced, peak, peak < 1.0e-6f ? "OK" : "FAIL");
        if (peak >= 1.0e-6f) ++failures;
    }

    // ---- 2. every preset
    LumenProcessor proc;
    proc.setPlayConfigDetails (0, 2, sr, announced);
    proc.prepareToPlay (sr, announced);
    const auto& presets = lumen::getFactoryPresets();
    for (int i = 0; i < (int) presets.size(); ++i)
    {
        proc.loadPreset (i);
        proc.reset();
        const auto& preset = presets[(size_t) i];
        auto events = phraseFor (preset.category, sr);
        // presets where the mod wheel opens the filter: sweep it up halfway through the demo
        for (const auto& [id, v] : preset.values)
            if (id == "wheelCutoff" && v > 0.0f)
            {
                for (int k = 0; k <= 40; ++k)
                    events.push_back ({ (int) ((2.4 + 0.04 * k) * sr), juce::MidiMessage::controllerEvent (1, 1, k * 100 / 40) });
                std::stable_sort (events.begin(), events.end(), [] (const Event& x, const Event& y) { return x.time < y.time; });
            }
        const int total = (int) (sr * 8.0);
        juce::AudioBuffer<float> full (2, total);
        full.clear();

        size_t next = 0;
        int pos = 0, b = 0;
        bool finite = true;
        while (pos < total)
        {
            const int n = juce::jmin (hostSizes[b++ % 8], total - pos);
            juce::AudioBuffer<float> buf (2, n);
            juce::MidiBuffer midi;
            while (next < events.size() && events[next].time < pos + n)
            {
                midi.addEvent (events[next].msg, juce::jmax (0, events[next].time - pos));
                ++next;
            }
            proc.processBlock (buf, midi);
            for (int c = 0; c < 2; ++c)
            {
                const float* d = buf.getReadPointer (c);
                for (int s = 0; s < n; ++s) if (! std::isfinite (d[s])) finite = false;
                full.copyFrom (c, pos, buf, c, 0, n);
            }
            pos += n;
        }

        const float peak = full.getMagnitude (0, total);
        const float rms = 0.5f * (full.getRMSLevel (0, 0, total) + full.getRMSLevel (1, 0, total));
        const bool ok = finite && peak > 0.02f && peak <= 1.0f;
        std::printf ("%2d %-18s %-6s peak %5.3f (%6.1f dBFS)  rms %6.1f dBFS  %s\n", i + 1,
                     preset.name.toRawUTF8(), preset.category.toRawUTF8(), peak,
                     juce::Decibels::gainToDecibels (peak), juce::Decibels::gainToDecibels (rms),
                     ok ? "OK" : "FAIL");
        if (! ok) ++failures;

        auto file = outDir.getChildFile (juce::String (i + 1).paddedLeft ('0', 2) + " " + preset.name + ".wav");
        file.deleteFile();
        juce::WavAudioFormat wav;
        auto* stream = new juce::FileOutputStream (file);
        if (std::unique_ptr<juce::AudioFormatWriter> w { wav.createWriterFor (stream, sr, 2, 24, {}, 0) })
            w->writeFromAudioSampleBuffer (full, 0, total);
        else
            delete stream;
    }

    // ---- 3. screenshot of the plugin window (used for checking the UI and on the website)
    {
        LumenProcessor shotProc;
        shotProc.setPlayConfigDetails (0, 2, sr, announced);
        shotProc.prepareToPlay (sr, announced);
        shotProc.loadPreset (0);
        struct Look { const char* file; bool dark; int glow; };
        const Look looks[] = { { "lumen-ui.png", false, 11 }, { "lumen-ui-dark.png", true, 11 },
                               { "lumen-ui-glow.png", true, 0 }, { "lumen-ui-glow-blue.png", true, 7 } };
        for (const auto& look : looks)
        {
            const bool dark = look.dark;
            shotProc.darkSkin = dark;
            shotProc.glowMode = look.glow;
            std::unique_ptr<juce::AudioProcessorEditor> editor (shotProc.createEditor());
            const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);
            auto shot = outDir.getChildFile (look.file);
            shot.deleteFile();
            juce::FileOutputStream os (shot);
            juce::PNGImageFormat png;
            const bool ok = os.openedOk() && png.writeImageToStream (image, os);
            std::printf ("UI screenshot (%s) %dx%d: %s\n", look.file, image.getWidth(), image.getHeight(), ok ? "OK" : "FAIL");
            if (! ok) ++failures;
        }
    }

    // ---- 4. licence flow, stress tests (and, in licensed builds, the demo limit)
    extra::licenseTests();
    extra::stressTests();
    extra::arpTests();
   #if LUMEN_LICENSING
    extra::licensedBuildTests (outDir);
   #endif
    failures += extra::failures;

    std::printf ("%s (%d failure%s)\n", failures == 0 ? "ALL CHECKS PASSED" : "CHECKS FAILED",
                 failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
