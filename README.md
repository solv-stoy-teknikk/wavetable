r to# Sølv Wavetable

A dual-oscillator wavetable synthesizer audio plugin built with [JUCE 8](https://juce.com).

**Formats:** VST3 · LV2  
**Developer:** [Sølv Teknikk](https://github.com/solv-stoy-teknikk)

---

## Features

### Synthesis Engine
- **Dual wavetable oscillators** (Osc A and Osc B) — independent shape, level, frequency ratio, and detune
- **10 built-in wavetable shapes** — Sine, Triangle, Saw, Square, Pulse 25%, Super Saw, Organ, Digital, Warm, Harsh
- **Wavetable morphing** — smoothly interpolate between any two shapes per oscillator
- **Unison** — up to 7 stacked voices per oscillator with configurable spread (cents)
- **8-voice polyphony**
- **Per-voice ADSR** envelope with configurable attack, decay, sustain, and release
- **State-variable filter** — lowpass with cutoff and resonance controls

### Modulation
- **LFO** with four waveforms: Sine, Triangle, Saw, Square
- **Tempo sync** — LFO rate lockable to DAW BPM with full note-length grid (1/32 to 8/1, including triplets and dotted values)
- **LFO targets** — Osc A/B morph/level/ratio, filter cutoff/resonance, delay time/feedback/mix, reverb mix

### Effects
- **Analog-style stereo delay** — adjustable time, feedback, wet/dry mix, and LFO modulation for subtle chorus/widening; tempo-syncable delay time
- **Reverb** — algorithmic Freeverb (room size, damping, stereo width, decay time) with optional convolution mode via custom IR file loading

### Interface
- **Custom look & feel** — Chakra Petch typeface, SVG knobs, and textured background
- **Wavetable oscillator panels** — per-oscillator shape selection, morph target, morph position, level, ratio, and detune
- **CRT oscilloscope display** — phosphor-green waveform visualisation of the current (morphed) wavetable
- **Unison panel** — voice count and spread controls
- **ADSR display** — real-time visual envelope
- **Stereo level meters** — peak output metering
- **Soft keyboard** — 3-octave virtual keyboard (C2–C5) with mouse and computer-keyboard input
- **Preset manager** — save and load parameter snapshots as XML files (`~/Documents/Solv/Presets/`)

---

## Requirements

| Dependency | Version |
|---|---|
| [JUCE](https://github.com/juce-framework/JUCE) | 8.x |
| CMake | 3.22+ |
| C++ | 17 |
| Ninja / Make | any recent |

On Linux, also install:
```sh
# Debian / Ubuntu
sudo apt install libfreetype-dev libx11-dev libxext-dev libxinerama-dev \
                 libxrandr-dev libxcursor-dev libgl1-mesa-dev libasound2-dev \
                 libcurl4-openssl-dev
```

---

## Building

JUCE is expected at `~/JUCE`. Override with `-DJUCE_PATH=` if yours is elsewhere.

```sh
# Clone / enter the project
git clone https://github.com/solv-stoy-teknikk/solv-wavetable.git
cd solv-wavetable

# Configure
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build everything (plugin + standalone app)
cmake --build build -j$(nproc)
```

### Build individual targets

```sh
# VST3 plugin only
cmake --build build --target solvwt_plugin_VST3 -j$(nproc)

# LV2 plugin only
cmake --build build --target solvwt_plugin_LV2 -j$(nproc)

# Standalone application
cmake --build build --target solvwt -j$(nproc)
```

### Debug build

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j$(nproc)
```

---

## Installation

After a Release build, the plugin is automatically copied to:

| Format | Destination |
|---|---|
| VST3 | `~/.vst3/solvwt_plugin.vst3` |
| LV2 | `~/.lv2/solvwt_plugin.lv2` |

For a manual install:
```sh
# VST3
cp -r build/solvwt_plugin_artefacts/Release/VST3/solvwt_plugin.vst3 ~/.vst3/

# LV2
cp -r build/solvwt_plugin_artefacts/Release/LV2/solvwt_plugin.lv2 ~/.lv2/
```

Then rescan plugins in your DAW or plugin host (e.g. `carla --discover`).

---

## Project Structure

```
solv-wavetable/
├── CMakeLists.txt          # CMake build definition
├── solv-wavetable.jucer    # Projucer project (legacy reference)
├── Source/
│   ├── WavetableVoice.h    # Wavetable data, oscillator & voice
│   ├── WavetablePanel.h    # Per-oscillator control panel + CRT display
│   ├── SynthAudioEngine.h  # Engine: synth + delay + reverb
│   ├── SolvLFO.h           # LFO with tempo sync
│   ├── SyncUtils.h         # Note-length / BPM utilities
│   ├── PluginProcessor.*   # JUCE AudioProcessor
│   ├── PluginEditor.*      # Plugin GUI
│   ├── MainComponent.*     # Standalone app component
│   ├── Main.cpp            # Standalone entry point
│   ├── ADSRDisplay.h       # Envelope visualisation widget
│   ├── LevelMeter.h        # Stereo peak meter widget
│   ├── SoftKeyboard.h      # On-screen MIDI keyboard
│   ├── SolvLookAndFeel.*   # Custom JUCE look & feel
│   └── PresetManager.h     # XML preset save / load
└── Assets/
    ├── fonts/              # Chakra Petch typeface
    ├── graphics/           # SVG knobs, logo, background
    └── icon.png
```

---

## License

Copyright © 2026 Sølv Teknikk. All rights reserved.
