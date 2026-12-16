# Lumen

Lumen is a polyphonic synth plugin for moody, late-night R&B production. It covers FM electric pianos, glassy bells, wide pads, smooth sine and triangle leads, and gliding 808s. It's built with [JUCE](https://juce.com).

## Sound engine

- 12 voices, plus a **Mono** mode with legato glide for leads and 808 slides
- **Unison:** up to 7 stacked, detuned copies of oscillator A, with a Spread control, for supersaw-style leads and stabs
- Two band-limited oscillators (sine, triangle, saw, square). Osc B has its own level, octave (-2 to +2) and detune. There is also a sub oscillator.
- **FM / Tine** layer for electric pianos and bells: a carrier/modulator pair with selectable ratio (0.5 to 14), index and decay, plus a separate "tine" for the bright attack of a tine EP. Harder playing gives a brighter sound, and high notes decay faster, like a real EP.
- A clean resonant low-pass filter with envelope amount, key tracking and velocity response
- A 24 dB ladder filter mode (the **LADDER** switch on the filter panel)
- Separate amp and filter ADSR envelopes. Default releases are short so notes stop soon after you let go.
- An LFO with a **Delay** fade-in for natural vibrato on leads. The mod wheel also adds vibrato.
- Motion: stereo voice spread (**Width**), stereo **Tremolo**/auto-pan, and chorus
- Effects: drive, ping-pong delay with low/high cut on the repeats, reverb, and a master level with a transparent soft clipper
- 78 factory presets in Rage, Basic, Keys, Bells, Pads, Leads, Bass, Plucks and Arps. The 12 Arps switch on the built-in arpeggiator (six patterns, 1/4 to 1/32 notes with triplets, swing, gate, up to 3 octaves, locked to the host tempo) for plugg, house, hyperpop and rage beats. The 16 Rage presets are thick, bright, driven synths for rage and hyperpop trap (stacked detuned saws, glide, hard drive, FM bells, distorted basses, mostly dry). The 20 Basic presets are clean starting sounds (saw, square, sine and triangle leads, brass, strings, pads, basses, plucks, organ, clav, simple EP and bell) with no reverb or delay. DAWs also see them as host programs.
- Sustain pedal, pitch bend (±2 semitones), mod wheel and aftertouch. The **Performance** panel sets velocity response and how much the mod wheel and aftertouch move vibrato and the filter.
- A resizable window, from 60% to 150% of the design size, plus a Size menu (Small, Medium, Large)
- **Three skins.** The **DARK** button switches light and dark. The **GLOW** menu next to it turns on the ambient glow skin: colour-coded LED lighting behind every knob, active button and piano key. Pick Multi (Anime) or one of 10 single colours (cyan, pink, amber, emerald, purple, crimson red, electric blue, lime, gold, ice white), or Off. Lumen remembers your choice.

## Formats and DAWs

| DAW | Format | Notes |
|---|---|---|
| FL Studio | VST3 | Windows and macOS |
| Ableton Live | VST3 / AU | Windows and macOS |
| Logic Pro | AU | macOS |
| Pro Tools | AAX | Needs the Avid AAX SDK and Avid signing (see below) |

## Download

Get the latest zip from the repo's **Releases** page. **Lumen-Preset-Demos.zip** has a WAV of every preset, so you can hear them before installing.

### Install
- **macOS VST3 (FL Studio, Ableton):** copy `Lumen.vst3` to `~/Library/Audio/Plug-Ins/VST3/`
- **macOS AU (Logic):** copy `Lumen.component` to `~/Library/Audio/Plug-Ins/Components/`, then restart Logic.
- **Windows VST3:** copy `Lumen.vst3` to `C:\Program Files\Common Files\VST3\`

Unsigned builds on macOS: if Gatekeeper blocks the plugin, run
`xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Lumen.vst3`. Do the same for `Lumen.component` and `Lumen.app`.

In FL Studio, go to **Options → Manage plugins → Find installed plugins**. Lumen appears as an instrument from "Lumen Audio".

Lumen used to be called Velvet. If you installed Velvet, delete `Velvet.vst3` and `Velvet.component`. Lumen is a separate plugin, so old projects that used Velvet keep pointing at Velvet.

### Use without a DAW
Run `Lumen.app` (Mac) or `Lumen.exe` (Windows). Set your audio output under **Options → Audio/MIDI Settings**.

## Build it yourself
You need CMake 3.22+ and a C++17 compiler (Xcode on Mac, Visual Studio 2022 on Windows). CMake downloads JUCE automatically.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The plugins end up in `build/Lumen_artefacts/Release/`.

The CI workflow (`.github/workflows/build.yml`) builds macOS (universal arm64/x86_64), Windows and Linux. It also runs `Tools/RenderCheck.cpp`, which confirms that a freshly loaded plugin is silent even when the host sends larger blocks than it announced, and renders a demo WAV of each preset. Pushing a `v*` tag publishes a release.

### Pro Tools (AAX)
1. Create a free Avid developer account and download the AAX SDK.
2. Build with `cmake -B build -DAAX_SDK_PATH=/path/to/aax-sdk`.
3. Pro Tools only loads signed AAX plugins, which needs Avid's PACE/iLok signing tools.

## Project layout

```
Source/
  SynthEngine.h       oscillators, FM/tine, filter, voices, voice allocation (real-time safe)
  PluginProcessor.*   parameters, MIDI, FX chain, presets/state
  PluginEditor.*      UI: look-and-feel, preset browser, knob panels, keyboard
  Presets.*           factory presets (overrides on top of parameter defaults)
Tools/
  RenderCheck.cpp     headless audio check + preset demo renderer (CI)
```

To add a preset, add an entry to `Source/Presets.cpp`. Any parameter you leave out uses its default value.

## Website
`site/` is a static landing page (`index.html`, `styles.css`, `app.js`, plus `assets/` with the UI screenshot and MP3 previews). It has no build step, so any static host works, such as GitHub Pages, Netlify or Vercel. The download buttons link to the latest GitHub release.

## Brand and launch
`brand/` has the logo artwork (`logo.html` plus rendered PNGs). `docs/LAUNCH.md` covers the domain, business email, payments and Instagram plan.
