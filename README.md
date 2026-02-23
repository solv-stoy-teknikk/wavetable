# Sølv FM

A 4-operator FM synthesizer audio plugin built with [JUCE 8](https://juce.com).

**Formats:** VST3 · LV2  
**Developer:** [Sølv Teknikk](https://github.com/solv-stoy-teknikk)

---

## Features

### Synthesis Engine
- **4-operator FM synthesis** — per-operator level, frequency ratio, and modulation index
- **8-voice polyphony**
- **Per-voice ADSR** envelope with configurable attack, decay, sustain, and release
- **State-variable filter** — lowpass/highpass/bandpass with resonance control

### Modulation
- **LFO** with four waveforms: Sine, Triangle, Saw, Square
- **Tempo sync** — LFO rate lockable to DAW BPM with full note-length grid (1/32 to 8/1, including triplets and dotted values)
- **LFO targets** — per-operator level/ratio/mod-index, filter cutoff/resonance, delay time/feedback/mix, reverb mix

### Effects
- **Analog-style stereo delay** — adjustable time, feedback, wet/dry mix, and LFO modulation for subtle chorus/widening
- **Convolution reverb** — IR-based with wet/dry mix control

### Interface
- **Custom look & feel** — Chakra Petch typeface, SVG knobs, and textured background
- **Operator panels** — per-operator FM controls laid out as a matrix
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

JUCE is expected at `~/opt/JUCE`. Override with `-DJUCE_PATH=` if yours is elsewhere.

```sh
# Clone / enter the project
git clone https://github.com/solv-stoy-teknikk/solv.git
cd solv

# Configure
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build everything (plugin + standalone app)
cmake --build build -j$(nproc)
```

### Build individual targets

```sh
# VST3 plugin only
cmake --build build --target solvfm_plugin_VST3 -j$(nproc)

# LV2 plugin only
cmake --build build --target solvfm_plugin_LV2 -j$(nproc)

# Standalone application
cmake --build build --target solvfm -j$(nproc)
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
| VST3 | `~/.vst3/solvfm_plugin.vst3` |
| LV2 | `~/.lv2/solvfm_plugin.lv2` |

For a manual install:
```sh
# VST3
cp -r build/solvfm_plugin_artefacts/Release/VST3/solvfm_plugin.vst3 ~/.vst3/

# LV2
cp -r build/solvfm_plugin_artefacts/Release/LV2/solvfm_plugin.lv2 ~/.lv2/
```

Then rescan plugins in your DAW or plugin host (e.g. `carla --discover`).

---

## Project Structure

```
solv/
├── CMakeLists.txt          # CMake build definition
├── solv.jucer              # Projucer project (legacy reference)
├── Source/
│   ├── FMVoice.h           # FM operator & voice
│   ├── SynthAudioEngine.h  # Engine: synth + delay + reverb
│   ├── SolvLFO.h           # LFO with tempo sync
│   ├── SyncUtils.h         # Note-length / BPM utilities
│   ├── PluginProcessor.*   # JUCE AudioProcessor
│   ├── PluginEditor.*      # Plugin GUI
│   ├── MainComponent.*     # Standalone app component
│   ├── Main.cpp            # Standalone entry point
│   ├── ADSRDisplay.h       # Envelope visualisation widget
│   ├── LevelMeter.h        # Stereo peak meter widget
│   ├── OperatorPanel.h     # Per-operator FM control panel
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
