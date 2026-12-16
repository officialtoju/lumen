// Renders a vertical (1080x1920) promo video of the real Lumen interface, cut to a beat.
// Only the plugin's own interface is shown. The audio is the beat alone (added by ffmpeg in CI).
//
//   LumenPromo <beat.wav> <frames-out (fifo or file)> <info-out.txt> [bpm] [startSeconds or "auto"]
//
// It picks a 15-second window of the beat (1 bar before the biggest drop, unless a start is given),
// writes that choice to info-out.txt ("start=<s>\nduration=<s>"), then streams raw BGRA frames.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/Presets.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstdio>
#include <map>

namespace
{
constexpr int W = 1080, H = 1920, FPS = 30;
constexpr int totalBeats = 36;           // 9 bars; the end card holds until videoSeconds
constexpr double videoSeconds = 15.0;
constexpr float snapScale = 3.0f;        // interface snapshots at 3x (3000 x 1920)

using juce::Colour;
using R = juce::Rectangle<float>;

// ---------------------------------------------------------------- beat analysis
double findStart (const juce::File& wav, double bpm)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (wav));
    if (reader == nullptr) { std::fprintf (stderr, "can't read %s\n", wav.getFullPathName().toRawUTF8()); return 0.0; }
    const double sr = reader->sampleRate;
    const int len = (int) reader->lengthInSamples;
    juce::AudioBuffer<float> buf ((int) reader->numChannels, len);
    reader->read (&buf, 0, len, 0, true, true);

    int first = 0;
    for (; first < len; ++first)
    {
        float m = 0;
        for (int c = 0; c < buf.getNumChannels(); ++c) m = juce::jmax (m, std::abs (buf.getSample (c, first)));
        if (m > 0.03f) break;
    }
    const double t0 = first / sr, barLen = 4.0 * 60.0 / bpm;
    const int bars = (int) ((len / sr - t0) / barLen);
    std::vector<double> e ((size_t) juce::jmax (0, bars));
    for (int b = 0; b < bars; ++b)
    {
        const int s0 = (int) ((t0 + b * barLen) * sr), n = (int) (barLen * sr);
        double acc = 0;
        for (int c = 0; c < buf.getNumChannels(); ++c) acc += buf.getRMSLevel (c, s0, juce::jmin (n, len - s0));
        e[(size_t) b] = acc / buf.getNumChannels();
    }
    auto mean = [&] (int a, int n) { double s = 0; for (int i = a; i < a + n; ++i) s += e[(size_t) i]; return s / n; };

    int best = 2; double bestScore = -1;
    for (int d = 2; d + 9 <= bars; ++d)
    {
        const double score = (mean (d, 4) - mean (d - 2, 2)) + 0.5 * mean (d, 8);
        if (score > bestScore) { bestScore = score; best = d; }
    }
    std::fprintf (stderr, "beat: %.1f s, first sound at %.3f s, %d bars of %.3f s\n", len / sr, t0, bars, barLen);
    for (int b = 0; b < bars; ++b) std::fprintf (stderr, "%s%.3f", b ? " " : "bar rms: ", e[(size_t) b]);
    std::fprintf (stderr, "\ndrop picked at bar %d (video starts 1 bar before it)\n", best + 1);
    return bars >= 12 ? t0 + (best - 1) * barLen : t0;
}

// ---------------------------------------------------------------- interface snapshots
struct UiState
{
    int preset = 0; bool dark = true; int glow = skin::GlowMulti;
    std::vector<int> notes;
    std::map<juce::String, float> params; // normalised 0..1 overrides
    juce::String key() const
    {
        juce::String k; k << preset << "/" << (int) dark << "/" << glow << "/";
        for (int n : notes) k << n << ",";
        for (auto& [id, v] : params) k << id << "=" << juce::roundToInt (v * 200) << ";";
        return k;
    }
};

class Snapshotter
{
public:
    Snapshotter()
    {
        proc.setPlayConfigDetails (0, 2, 48000.0, 512);
        proc.prepareToPlay (48000.0, 512);
    }
    juce::Image get (const UiState& s)
    {
        const auto k = s.key();
        if (k == lastKey) return last;
        if (s.preset != currentPreset) { proc.loadPreset (s.preset); currentPreset = s.preset; base.clear(); }
        for (auto& [id, v] : s.params)
            if (auto* p = proc.apvts.getParameter (id))
            {
                if (! base.count (id)) base[id] = p->getValue();
                p->setValueNotifyingHost (v);
            }
        for (auto it = base.begin(); it != base.end();)  // params no longer animated go back to the preset value
            if (! s.params.count (it->first)) { if (auto* p = proc.apvts.getParameter (it->first)) p->setValueNotifyingHost (it->second); it = base.erase (it); }
            else ++it;
        proc.keyboardState.allNotesOff (0);
        for (int n : s.notes) proc.keyboardState.noteOn (1, n, 0.9f);
        proc.darkSkin = s.dark;
        proc.glowMode = s.glow;
        proc.uiScale = 1.0f;
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        last = editor->createComponentSnapshot (editor->getLocalBounds(), true, snapScale);
        lastKey = k;
        ++renders;
        return last;
    }
    int presetIndex (const juce::String& name) const
    {
        const auto& p = lumen::getFactoryPresets();
        for (int i = 0; i < (int) p.size(); ++i) if (p[(size_t) i].name == name) return i;
        std::fprintf (stderr, "preset not found: %s\n", name.toRawUTF8());
        return 0;
    }
    int renders = 0;
private:
    LumenProcessor proc;
    int currentPreset = -1;
    std::map<juce::String, float> base;
    juce::String lastKey;
    juce::Image last;
};

// ---------------------------------------------------------------- drawing helpers
juce::Font font (float h, bool bold = true)
{
    return juce::Font (juce::FontOptions ("Inter", h, bold ? juce::Font::bold : juce::Font::plain));
}

float easeOut (float x) { x = juce::jlimit (0.0f, 1.0f, x); return 1.0f - std::pow (1.0f - x, 3.0f); }

// Big text with a coloured glow. pop 0..1 animates it in (scale + fade).
void text (juce::Graphics& g, const juce::String& s, R area, float size, Colour col, Colour glow,
           float pop = 1.0f, juce::Justification j = juce::Justification::centred, bool bold = true)
{
    if (pop <= 0.0f) return;
    juce::GlyphArrangement ga;
    ga.addFittedText (font (size, bold), s, area.getX(), area.getY(), area.getWidth(), area.getHeight(), j, 3, 1.0f);
    juce::Path p;
    ga.createPath (p);
    const float e = easeOut (pop);
    const float sc = 0.82f + 0.18f * e;
    const auto c = area.getCentre();
    p.applyTransform (juce::AffineTransform::scale (sc, sc, c.x, c.y));
    if (! glow.isTransparent())
        juce::DropShadow (glow.withMultipliedAlpha (e), (int) (size * 0.45f), {}).drawForPath (g, p);
    g.setColour (col.withMultipliedAlpha (e));
    g.fillPath (p);
}

// Draws part of the interface snapshot (src in 0..1 interface coordinates) into dest, with rounded corners.
void ui (juce::Graphics& g, const juce::Image& img, R src, R dest, float corner = 28.0f, float shadow = 1.0f)
{
    const float iw = (float) img.getWidth(), ih = (float) img.getHeight();
    const R s (src.getX() * iw, src.getY() * ih, src.getWidth() * iw, src.getHeight() * ih);
    juce::Path clip;
    clip.addRoundedRectangle (dest, corner);
    if (shadow > 0)
        juce::DropShadow (juce::Colours::black.withAlpha (0.6f * shadow), 70, { 0, 26 }).drawForPath (g, clip);
    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (clip);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.setOpacity (1.0f); // images are drawn with the current colour's alpha, which the shadow just changed
    g.drawImageTransformed (img, juce::AffineTransform::translation (-s.getX(), -s.getY())
                                    .scaled (dest.getWidth() / s.getWidth(), dest.getHeight() / s.getHeight())
                                    .translated (dest.getX(), dest.getY()));
}

// dest rect of a given width for src, centred at (cx, cy), keeping the aspect ratio
R fit (R src, float width, float cx, float cy)
{
    const float h = width * (src.getHeight() * 1920.0f) / (src.getWidth() * 3000.0f);
    return R (cx - width * 0.5f, cy - h * 0.5f, width, h);
}

void background (juce::Graphics& g, Colour glow, float strength)
{
    g.setGradientFill (juce::ColourGradient (Colour (0xff070912), 0, 0, Colour (0xff0b1030), 0, (float) H, false));
    g.fillAll();
    g.setGradientFill (juce::ColourGradient (glow.withAlpha (0.55f * strength), W * 0.5f, H * 0.5f,
                                             glow.withAlpha (0.0f), W * 0.5f + 900.0f, H * 0.5f, true));
    g.fillRect (0, 0, W, H);
}

Colour glowColour (int mode)
{
    switch (mode)
    {
        case skin::GlowCyan:    return Colour (0xff22d3ee);
        case skin::GlowPink:    return Colour (0xffec4899);
        case skin::GlowAmber:   return Colour (0xfff59e0b);
        case skin::GlowEmerald: return Colour (0xff10b981);
        case skin::GlowPurple:  return Colour (0xffa855f7);
        case skin::GlowCrimson: return Colour (0xffef4444);
        case skin::GlowBlue:    return Colour (0xff3b82f6);
        case skin::GlowLime:    return Colour (0xff84cc16);
        case skin::GlowGold:    return Colour (0xffeab308);
        case skin::GlowIce:     return Colour (0xffe0f2fe);
        case skin::GlowMulti:   return Colour (0xff8b5cf6);
        default:                return Colour (0xff2563eb);
    }
}

const Colour white (0xffffffff), blue (0xff3b82f6), soft (0xffc7d2fe);
}

int main (int argc, char** argv)
{
    if (argc < 4)
    {
        std::fprintf (stderr, "usage: LumenPromo beat.wav frames.raw info.txt [bpm] [start|auto]\n");
        return 2;
    }
    juce::ScopedJuceInitialiser_GUI init;
    const auto cwd = juce::File::getCurrentWorkingDirectory();
    const double bpm = argc > 4 ? juce::String (argv[4]).getDoubleValue() : 147.0;
    const juce::String startArg = argc > 5 ? juce::String (argv[5]).trim() : "auto";
    const double beatLen = 60.0 / bpm;
    const double start = (startArg.isEmpty() || startArg == "auto") ? findStart (cwd.getChildFile (argv[1]), bpm)
                                                                     : startArg.getDoubleValue();
    const double duration = juce::jmax (videoSeconds, totalBeats * beatLen);
    cwd.getChildFile (argv[3]).replaceWithText ("start=" + juce::String (start, 3) + "\nduration=" + juce::String (duration, 3) + "\n", false, false, "\n");
    std::fprintf (stderr, "video: start %.3f s, %.3f s long, %d BPM\n", start, duration, (int) bpm);

    std::FILE* out = std::fopen (cwd.getChildFile (argv[2]).getFullPathName().toRawUTF8(), "wb");
    if (out == nullptr) { std::fprintf (stderr, "can't open frame output\n"); return 1; }

    Snapshotter snap;
    auto P = [&] (const char* n) { return snap.presetIndex (n); };
    const juce::Image logo = juce::ImageFileFormat::loadFrom (cwd.getChildFile ("brand/lumen-logo-clear.png"));

    // presets and what they're called on screen
    struct Shown { int preset; const char* name; const char* cat; };
    const Shown dropPresets[] = { { P ("Rage Lead"), "Rage Lead", "RAGE" }, { P ("Hyper Lead"), "Hyper Lead", "RAGE" },
                                  { P ("Rage Stab"), "Rage Stab", "RAGE" }, { P ("Alien Lead"), "Alien Lead", "RAGE" },
                                  { P ("Siren Lead"), "Siren Lead", "RAGE" }, { P ("Glass Rage"), "Glass Rage", "RAGE" },
                                  { P ("Rage Bell"), "Rage Bell", "RAGE" }, { P ("Rage 808"), "Rage 808", "RAGE" } };
    const Shown browse[] = { { P ("Crystal EP"), "Crystal EP", "Keys" }, { P ("Crystal Bell"), "Crystal Bell", "Bells" },
                             { P ("Crystal Pad"), "Crystal Pad", "Pads" }, { P ("Honey Lead"), "Honey Lead", "Leads" },
                             { P ("808 Sub Glide"), "808 Sub Glide", "Bass" }, { P ("Plugg Bells"), "Plugg Bells", "Arps" } };
    // the new arpeggiator sounds: plugg, house and hyperpop
    struct ArpShown { const char* name; const char* style; };
    const ArpShown arpShow[] = { { "Plugg Bells", "PLUGG" }, { "House Pluck", "HOUSE" }, { "Hyper Arp", "HYPERPOP" },
                                 { "Dream Plugg", "PLUGG" }, { "Club Stab Arp", "HOUSE" }, { "Pop Glitch", "HYPERPOP" } };
    struct Look { bool dark; int glow; const char* name; };
    const Look looks[] = { { false, skin::GlowOff, "LIGHT" }, { true, skin::GlowOff, "DARK" },
                           { true, skin::GlowMulti, "GLOW  MULTI" }, { true, skin::GlowCyan, "GLOW  CYAN" },
                           { true, skin::GlowPink, "GLOW  PINK" }, { true, skin::GlowAmber, "GLOW  AMBER" },
                           { true, skin::GlowPurple, "GLOW  PURPLE" }, { true, skin::GlowCrimson, "GLOW  RED" } };
    // chords (MIDI notes) that move with the beat: F minor-ish rage progression
    const std::vector<std::vector<int>> chords = { { 53, 60, 65, 68 }, { 49, 56, 61, 65 }, { 51, 58, 63, 67 }, { 48, 55, 60, 64 } };
    const int riff[] = { 65, 68, 72, 70, 68, 65, 63, 60, 65, 68, 72, 75, 72, 70, 68, 67 };

    const R full (0, 0, 1, 1);
    const int frames = (int) std::round (duration * FPS);
    juce::Image frame (juce::Image::ARGB, W, H, true);
    const auto t0 = juce::Time::getMillisecondCounterHiRes();

    for (int f = 0; f < frames; ++f)
    {
        const double t = f / (double) FPS;
        const double bt = t / beatLen;
        const int b = (int) bt;
        const float ph = (float) (bt - b);            // 0..1 within the beat
        const float punch = std::exp (-ph * 6.0f);    // 1 on the beat, fades out
        const int bar = b / 4;
        auto popAt = [&] (double beat) { return (float) ((bt - beat) / 0.35); }; // text pop-in starting at a beat

        juce::Graphics g (frame);
        UiState st;
        st.preset = P ("Rage Lead");
        const bool heldHalf = ph < 0.55f;
        const auto& chord = chords[(size_t) (bar % 4)];

        if (b < 4) // ---- intro: headline builds up word by word
        {
            if (b >= 2 && heldHalf) st.notes = chord;
            const auto img = snap.get (st);
            background (g, glowColour (skin::GlowMulti), 0.6f + 0.4f * (float) (bt / 4.0));
            if (logo.isValid())
            {
                juce::Graphics::ScopedSaveState ss (g);
                g.setOpacity (easeOut ((float) bt / 0.8f));
                // the logo's dark-blue wordmark needs a light badge on the dark background
                juce::Path badge; badge.addRoundedRectangle (R (W * 0.5f - 90, 120, 180, 180), 44);
                g.setColour (white); g.fillPath (badge);
                g.drawImage (logo, R (W * 0.5f - 86, 124, 172, 172), juce::RectanglePlacement::centred);
            }
            text (g, "the best", R (40, 360, W - 80, 170), 150, white, blue, popAt (0));
            text (g, "synth VST.", R (40, 520, W - 80, 170), 150, white, blue, popAt (1));
            const float z = 1.0f + 0.1f * (float) (bt / 4.0);
            ui (g, img, full, fit (full, 1000 * z, W * 0.5f, 1150));
            text (g, "Studio-grade sound, zero clutter.", R (40, 1560, W - 80, 90), 56, soft, {}, popAt (2));
            text (g, "VST3  /  AU  /  Mac & Windows", R (40, 1650, W - 80, 70), 40, soft.withAlpha (0.7f), {}, popAt (3));
        }
        else if (b < 8) // ---- drop: a new Rage preset on every beat
        {
            const auto& s = dropPresets[b - 4];
            st.preset = s.preset;
            if (heldHalf) st.notes = { riff[(b - 4) * 2 % 16], riff[(b - 4) * 2 % 16] - 12 };
            const auto img = snap.get (st);
            background (g, glowColour (skin::GlowMulti), 0.8f + 0.4f * punch);
            text (g, "16 RAGE PRESETS", R (40, 250, W - 80, 110), 84, white, Colour (0xffec4899));
            const R src = (b % 2 == 0) ? R (0.0f, 0.0f, 0.72f, 0.62f) : R (0.12f, 0.0f, 0.72f, 0.62f);
            ui (g, img, src, fit (src, 1080 * (1.0f + 0.05f * punch), W * 0.5f, 860), 0, 0.6f);
            text (g, s.name, R (40, 1250, W - 80, 170), 130, white, Colour (0xffa855f7), 0.5f + ph * 3.0f);
            text (g, juce::String (b - 3) + " / 78", R (40, 1430, W - 80, 70), 44, soft.withAlpha (0.75f), {});
            g.setColour (white.withAlpha (0.18f * std::exp (-ph * 10.0f)));
            if (b % 4 == 0) g.fillAll();
        }
        else if (b < 14) // ---- NEW: the arpeggiator and its sounds, one on every beat
        {
            const int i = b - 8;
            const Colour lime (0xffa3e635);
            st.preset = P (arpShow[i].name);
            const int step = (int) (bt * 4.0);                       // one 16th note: the key that is playing moves along
            st.notes = { chord[(size_t) (step % 4)] + 12 * ((step / 4) % 2) };
            st.dark = true; st.glow = skin::GlowMulti;
            const auto img = snap.get (st);
            background (g, lime, 0.55f + 0.3f * punch);
            text (g, b < 10 ? "new arpeggiator." : "12 new arps.", R (40, 250, W - 80, 170), 112, white, lime, b < 10 ? popAt (8) : 1.0f);
            const R src (0.52f, 0.675f, 0.48f, 0.325f);
            ui (g, img, src, fit (src, 1040 * (1.0f + 0.04f * punch), W * 0.5f, 800), 26);
            text (g, arpShow[i].name, R (40, 1200, W - 80, 170), 124, white, Colour (0xffa855f7), 0.5f + ph * 3.0f);
            text (g, arpShow[i].style, R (40, 1380, W - 80, 90), 56, lime, {});
            text (g, "plugg  /  house  /  hyperpop  /  rage", R (40, 1500, W - 80, 70), 40, soft.withAlpha (0.7f), {});
        }
        else if (b < 18) // ---- skins: a new look on every beat
        {
            const auto& lk = looks[b - 14];
            st.preset = P ("Glass Rage");
            st.dark = lk.dark; st.glow = lk.glow;
            if (heldHalf) st.notes = chord;
            const auto img = snap.get (st);
            background (g, lk.dark ? glowColour (lk.glow) : Colour (0xff93c5fd), 0.9f);
            text (g, b < 16 ? "3 skins." : "11 glow colours.", R (40, 300, W - 80, 170), 130, white, glowColour (lk.glow));
            ui (g, img, full, fit (full, 1040 * (1.0f + 0.05f * punch), W * 0.5f, 980));
            text (g, lk.name, R (40, 1380, W - 80, 120), 90, white, glowColour (lk.glow), 0.4f + ph * 3.0f);
        }
        else if (b < 24) // ---- close-ups with moving knobs
        {
            const int seg = (b - 18) / 2;
            const float segT = (float) ((bt - 18 - seg * 2) / 2.0);  // 0..1 across the two beats
            const float sweep = 0.5f - 0.5f * std::cos (segT * juce::MathConstants<float>::twoPi);
            struct Close { R src; const char* title; const char* param; float lo, hi; };
            const Close closes[] = {
                { R (0.205f, 0.285f, 0.27f, 0.21f), "ladder filter", "cutoff", 0.25f, 0.95f },
                { R (0.715f, 0.685f, 0.285f, 0.2f), "arpeggiator", "arpSwing", 0.0f, 0.7f },
                { R (0.0f, 0.80f, 0.56f, 0.20f), "every key lights up", nullptr, 0, 0 } };
            const auto& c = closes[seg];
            st.preset = P (seg == 1 ? "House Pluck" : "Hyper Lead");
            if (c.param != nullptr)
            {
                st.params[c.param] = c.lo + (c.hi - c.lo) * sweep;
                if (seg == 1) { const int step = (int) (bt * 4.0); st.notes = { chord[(size_t) (step % 4)] + 12 * ((step / 4) % 2) }; }
                else if (heldHalf) st.notes = chord;
            }
            else
            {
                const int step = (int) (bt * 4.0) % 16;   // 16th-note run across the keys
                st.notes = { riff[step] - 12, riff[step] };
            }
            const auto img = snap.get (st);
            background (g, glowColour (skin::GlowMulti), 0.9f);
            text (g, c.title, R (40, 330, W - 80, 200), 110, white, blue, popAt (18 + seg * 2) );
            const float z = 1.0f + 0.08f * segT + 0.04f * (b % 2 == 0 ? punch : 0.0f);
            ui (g, img, c.src, fit (c.src, 1000 * z, W * 0.5f, 1040), 26);
        }
        else if (b < 30) // ---- preset browser: a different category on every beat
        {
            const int i = b - 24;
            const auto& s = browse[i];
            st.preset = s.preset;
            st.dark = true; st.glow = b < 27 ? skin::GlowMulti : skin::GlowCyan;
            if (heldHalf) st.notes = chord;
            const auto img = snap.get (st);
            background (g, glowColour (st.glow), 0.8f);
            const R src (0.008f, 0.09f, 0.20f, 0.80f);
            const float h = 1380.0f, w = h * (src.getWidth() * 3000.0f) / (src.getHeight() * 1920.0f);
            ui (g, img, src, R (60, 300, w, h), 26);
            const float x = 60 + w + 40, cw = W - x - 40;
            text (g, "78", R (x, 330, cw, 260), 250, white, blue, 1.0f, juce::Justification::centredLeft);
            text (g, "presets", R (x, 570, cw, 90), 70, soft, {}, 1.0f, juce::Justification::centredLeft);
            for (int k = 0; k < 6; ++k)
            {
                const bool on = k == i;
                text (g, browse[k].cat, R (x, 760 + k * 110.0f, cw, 100), on ? 80 : 58,
                      on ? white : soft.withAlpha (0.4f), on ? glowColour (st.glow) : Colour(), 1.0f,
                      juce::Justification::centredLeft);
            }
            text (g, s.name, R (60, 1720, W - 120, 110), 72, white, glowColour (st.glow), 0.4f + ph * 3.0f);
        }
        else // ---- end card
        {
            st.preset = P ("Rage Lead");
            if (heldHalf && b < 34) st.notes = chord;
            const auto img = snap.get (st);
            g.setGradientFill (juce::ColourGradient (Colour (0xffffffff), 0, 0, Colour (0xffdbeafe), 0, (float) H, false));
            g.fillAll();
            const float in = easeOut ((float) ((bt - 30) / 0.8));
            if (logo.isValid())
            {
                juce::Graphics::ScopedSaveState ss (g);
                g.setOpacity (in);
                const float s = 640 * (0.9f + 0.1f * in);
                g.drawImage (logo, R (W * 0.5f - s * 0.5f, 120, s, s), juce::RectanglePlacement::centred);
            }
            text (g, "$49.99", R (40, 780, W - 80, 170), 150, Colour (0xff1d4ed8), {}, popAt (30.5));
            text (g, "one-time payment, no subscription", R (40, 940, W - 80, 70), 42, Colour (0xff475569), {}, popAt (31));
            text (g, "FL Studio  /  Ableton Live  /  Logic Pro", R (40, 1010, W - 80, 60), 38, Colour (0xff64748b), {}, popAt (31.5));
            ui (g, img, full, fit (full, 940, W * 0.5f, 1370), 22, 0.7f);
            const float pp = easeOut (popAt (32));
            if (pp > 0)
            {
                const R pill (W * 0.5f - 450, 1700, 900, 120);
                g.setColour (Colour (0xff2563eb).withAlpha (pp));
                g.fillRoundedRectangle (pill, 60);
                text (g, "free trial  /  lumenaudiovst.com", pill, 46, white, {}, 1.0f);
            }
            // last half beat fades to black
            const float fade = (float) juce::jlimit (0.0, 1.0, (t - (duration - 0.3)) / 0.3);
            if (fade > 0) { g.setColour (juce::Colours::black.withAlpha (fade)); g.fillAll(); }
        }

        juce::Image::BitmapData bd (frame, juce::Image::BitmapData::readOnly);
        for (int y = 0; y < H; ++y)
            std::fwrite (bd.getLinePointer (y), 1, (size_t) (W * bd.pixelStride), out);
        if (f % 60 == 0)
            std::fprintf (stderr, "frame %d / %d  (%d interface renders, %.0f s)\n", f, frames, snap.renders,
                          (juce::Time::getMillisecondCounterHiRes() - t0) / 1000.0);
    }
    std::fclose (out);
    std::fprintf (stderr, "done: %d frames, %d interface renders\n", frames, snap.renders);
    return 0;
}
