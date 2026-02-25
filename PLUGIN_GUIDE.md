# Sølv Wavetable – Plugin Guide

## Features Overview

### Oscillators

Two independent wavetable oscillators (Osc A and Osc B), each with:

| Parameter | Description |
|---|---|
| Shape | Primary wavetable: Sine, Triangle, Saw, Square, Pulse 25%, Super Saw, Organ, Digital, Warm, Harsh |
| Morph Target | Secondary wavetable to interpolate towards |
| Morph | Blend position between Shape and Morph Target (0–1) |
| Level | Oscillator output amplitude |
| Ratio | Frequency multiplier relative to the played note |
| Detune | Fine detune in cents |

### Unison

- **Voice count** — 1 to 7 stacked unison voices per oscillator
- **Spread** — symmetric detune spread in cents across unison voices

### Envelope (ADSR)

Per-voice amplitude envelope with Attack, Decay, Sustain, and Release. All four stages can optionally be locked to DAW-tempo note lengths.

### Filter

State-variable lowpass filter per voice:

- **Cutoff** — filter frequency
- **Resonance** — filter Q
- **Enable** toggle

### LFO

Single LFO with:

| Parameter | Options |
|---|---|
| Shape | Sine, Triangle, Saw, Square |
| Rate | Free-running (Hz) or tempo-synced note length |
| Depth | Modulation amount |
| Target | Osc A Morph · Osc A Level · Osc A Ratio · Osc B Morph · Osc B Level · Osc B Ratio · Filter Cutoff · Filter Resonance · Delay Time · Delay Feedback · Delay Mix · Reverb Mix |

### Delay

Analog-style stereo delay:

- **Time** — delay time in ms (or tempo-synced note length)
- **Feedback** — signal fed back into the delay line
- **Mix** — wet/dry balance
- **Mod Depth / Rate** — LFO modulation on delay time for chorus/widening
- Slight stereo offset between left and right channels for width

### Reverb

Dual-mode reverb:

- **Algorithmic (Freeverb)** — Room Size, Damping, Stereo Width (early reflections), Decay Time, Mix
- **Convolution** — load a custom IR file via the "Load IR" button; automatically switches to convolution mode

---

## Building

JUCE is expected at `~/JUCE`. Override with `-DJUCE_PATH=` if needed.

```bash
# Configure (Debug)
cmake -B build -DCMAKE_BUILD_TYPE=Debug

# Build VST3 only
make -C build solvwt_plugin_VST3 -j$(nproc)

# Build LV2 only
make -C build solvwt_plugin_LV2 -j$(nproc)

# Build standalone application
make -C build solvwt -j$(nproc)
```

## Installation

After a Release build the plugin is automatically copied to:

| Format | Destination |
|---|---|
| VST3 | `~/.vst3/solvwt_plugin.vst3` |
| LV2 | `~/.lv2/solvwt_plugin.lv2` |

Rescan in your DAW or host after installation (e.g. `carla --discover`).

---

## Loading in Carla

1. Start Carla and click **Add Plugin**.
2. Select the format (VST3 or LV2) and search for "Sølv Wavetable".
3. Double-click to add it to the rack.
4. Connect a MIDI source to the plugin's MIDI input and the audio outputs to your master bus.

Alternatively, run the **standalone application** (`solvwt`) and route audio/MIDI via JACK.

---

## Interface Reference

| Section | Controls |
|---|---|
| Title bar | Plugin name, stereo level meters, BPM slider, preset save/load |
| Osc A / Osc B | Shape, Morph Target, Morph knob, Level, Ratio, Detune; CRT oscilloscope display |
| Unison | Voice count, Spread |
| Envelope | Attack, Decay, Sustain, Release sliders; ADSR visualisation; tempo-sync toggles |
| Filter | Cutoff, Resonance, Enable toggle |
| LFO | Shape, Rate, Depth, Tempo Sync, Note Length, Target |
| Delay | Enable, Time, Feedback, Mix, Mod Depth, Mod Rate, Tempo Sync |
| Reverb | Enable, Room Size, Damping, Width, Decay Time, Mix, Load IR |
| Keyboard | 3-octave soft keyboard (C2–C5); `awsedftgyhujkolp;'` for computer keyboard input |

---

## File Structure

```
Source/
├── WavetableVoice.h       - Wavetable data, oscillator & voice implementation
├── WavetablePanel.h       - Per-oscillator control panel + CRT waveform display
├── SynthAudioEngine.h     - Synth engine, analog delay, reverb
├── SolvLFO.h              - LFO with tempo sync
├── SyncUtils.h            - Note-length / BPM utilities
├── ADSRDisplay.h          - Envelope visualisation widget
├── LevelMeter.h           - Stereo peak meter widget
├── SoftKeyboard.h         - On-screen MIDI keyboard
├── SolvLookAndFeel.h/cpp  - Custom JUCE look & feel
├── PresetManager.h        - XML preset save / load
├── PluginProcessor.h/cpp  - JUCE AudioProcessor
├── PluginEditor.h/cpp     - Plugin GUI
├── MainComponent.h/cpp    - Standalone application component
└── Main.cpp               - Standalone entry point
```

## Usage Tips

- **Morph sweep** — assign the LFO to "Osc A Morph" or "Osc B Morph" for animated timbres.
- **Unison pads** — set Osc A to Super Saw with 5–7 unison voices and a moderate spread.
- **Layer oscillators** — blend Osc A (e.g. Warm) and Osc B (e.g. Organ) at different levels for hybrid tones.
- **IR reverb** — load a real room or hall IR to replace the algorithmic reverb; any WAV/AIFF file is accepted.
- **Keyboard shortcuts** — use `awsedftgyhujkolp;'` mapped to white/black keys for quick note entry without a MIDI controller.
