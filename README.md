# Velvet

Velvet is a polyphonic synth plugin for moody, late-night R&B production: soft keys, wide pads, gliding 808s, airy leads and plucks. It's built with [JUCE](https://juce.com).

## Sound engine

- 12 voices, plus a **Mono** mode with legato glide (good for 808 slides)
- Two band-limited oscillators (sine, triangle, saw, square) with detune, plus a sub oscillator
- A resonant low-pass filter with soft saturation, envelope amount, key tracking and velocity response
- Separate amp and filter ADSR envelopes
- An LFO that can modulate the filter and the pitch (vibrato)
- Effects: drive, chorus, ping-pong delay, reverb, master level with a soft limiter
- 14 factory presets in Keys, Pads, Bass, Leads and Plucks. DAWs also see them as host programs.
- Sustain pedal and pitch bend (±2 semitones)

## Formats and DAWs

| DAW | Format | Notes |
|---|---|---|
| FL Studio | VST3 | Windows and macOS |
| Ableton Live | VST3 / AU | Windows and macOS |
| Logic Pro | AU | macOS, built automatically on Mac |
| Pro Tools | AAX | Needs the Avid AAX SDK and Avid signing (see below) |

## Getting the plugin

### Easiest: GitHub Actions
Push this folder to a GitHub repo. The workflow in `.github/workflows/build.yml` builds macOS (VST3 + AU, universal arm64/x86_64), Windows (VST3) and Linux. Download the files from the **Artifacts** section of the workflow run.

### Build locally
You need CMake 3.22+ and a C++17 compiler (Xcode on Mac, Visual Studio 2022 on Windows). CMake downloads JUCE automatically.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The plugins end up in `build/Velvet_artefacts/Release/`.

### Install
- **macOS VST3:** copy `Velvet.vst3` to `~/Library/Audio/Plug-Ins/VST3/`
- **macOS AU (Logic):** copy `Velvet.component` to `~/Library/Audio/Plug-Ins/Components/`, then restart Logic. If Logic says the plugin is unverified, run `auval -v aumu Vl01 Vlvt` in Terminal.
- **Windows VST3:** copy `Velvet.vst3` to `C:\Program Files\Common Files\VST3\`

Rescan plugins in your DAW. Velvet shows up as an instrument from "Velvet Audio".

> Unsigned builds on macOS: if Gatekeeper blocks the plugin, run
> `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Velvet.vst3` (and do the same for the `.component`).

### Pro Tools (AAX)
Avid doesn't let AAX be built without its SDK:
1. Create a free Avid developer account and download the AAX SDK.
2. Build with `cmake -B build -DAAX_SDK_PATH=/path/to/aax-sdk`.
3. Pro Tools only loads signed AAX plugins. Ask Avid for PACE/iLok signing tools, or use a Pro Tools Developer build for testing.

## Project layout

```
Source/
  SynthEngine.h       oscillators, filter, voices, voice allocation (real-time safe)
  PluginProcessor.*   parameters, MIDI, FX chain, presets/state
  PluginEditor.*      UI: look-and-feel, preset browser, knob panels, keyboard
  Presets.*           factory presets (overrides on top of parameter defaults)
```

To add a preset, add an entry to `Source/Presets.cpp`. Any parameter you leave out uses its default value.
