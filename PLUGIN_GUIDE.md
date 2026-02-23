# SOLVAdductive FM Synthesizer - Plugin Configuration Guide

## ✅ Completed Features

### 1. **Soft Keyboard**
- Custom 3-octave virtual keyboard (C2-C5, 37 keys)
- Mouse control: Click and drag to play notes
- Computer keyboard support: Keys `awsedftgyhujkolp;'` map to notes
- Visual feedback with color-coded pressed keys
- Integrated with MIDI keyboard state

### 2. **Project Configuration for Plugin Support**
The `.jucer` file has been updated with:
- Project type changed from `guiapp` to `audioplug`
- Plugin metadata configured:
  - Plugin Name: "SOLV FM Synth"
  - Plugin Type: Synth (MIDI instrument)
  - Accepts MIDI: Yes
  - Plugin formats: VST, VST3, LV2, Standalone
- Added required modules:
  - `juce_audio_plugin_client`
  - `juce_audio_processors`
  - `juce_audio_utils`

### 3. **Plugin Source Files Created**
- `PluginProcessor.h/cpp` - Audio processor for plugin hosting
- `PluginEditor.h` - Plugin GUI editor (header complete)
- GUI setup code ready to be finalized

##Enabling Plugin Support in Carla

### Method 1: Using Projucer (Recommended)

1. **Open the Project in Projucer:**
   ```bash
   Projucer solv.jucer
   ```

2. **Verify Plugin Settings:**
   - Ensure project type is "Audio Plug-In"
   - Check plugin formats include: VST, VST3, LV2,Standalone
   - Confirm MIDI input is enabled

3. **Save and Re-export:**
   - Save the project (Cmd+S / Ctrl+S)
   - Click "Save Project and Open in IDE..."
   - This will regenerate the Makefile with plugin targets

4. **Build Plugin Formats:**
   ```bash
   cd Builds/LinuxMakefile
   make CONFIG=Release -j$(nproc)
   ```

### Method 2: Manual Build Configuration

If Projucer isn't available, you can manually configure the plugin build:

1. **Install Plugin Headers:**
   ```bash
   sudo apt-get install lv2-dev vst-sdk
   ```

2. **The build system needs to be regenerated** to include:
   - VST/VST3 wrapper compilation
   - LV2 bundle creation
   - Plugin manifest files

### Method 3: Using Current Standalone in Car La

While plugin formats are being set up, you can use the standalone version:

1. **Run standalone version:**
   ```bash
   ./Builds/LinuxMakefile/build/solv
   ```

2. **In Carla:**
   - Add → Other → JACK Application
   - Connect MIDI inputs to the standalone app
   - Route audio outputs in Carla patchbay

## Current Standalone Features

✅ **FM Synthesis:**
- 4 operators with independent level, ratio, and modulation
- Cascaded FM algorithm (Op4→3→2→1)
- 8-voice polyphony

✅ **Effects:**
- Analog-style delay with modulation
- Convolution reverb with algorithmic IR

✅ **Interface:**
- 3-octave soft keyboard
- Computer keyboard playing support
- Real-time parameter control
- Color-coded sections

✅ **MIDI:**
- Accepts MIDI from hardware controllers
- Internal keyboard state management
- Channel 1 MIDI routing

## Next Steps for Full Plugin Support

1. **Complete PluginEditor.cpp** - Finalize the GUI setup code
2. **Regenerate Build Files** - Use Projucer to create plugin build targets  
3. **Test Plugin Formats:**
   - VST: `~/.vst/solv.so`
   - VST3: `~/.vst3/solv.vst3/`
   - LV2: `~/.lv2/solv.lv2/`
4. **Scan in Carla** - Refresh plugin list to detect SOLV

## File Structure

```
Source/
├── FMVoice.h              - FM synthesis voice implementation
├── SynthAudioEngine.h     - Complete synth engine with effects
├── SoftKeyboard.h         - Virtual keyboard component
├── MainComponent.h/cpp    - Standalone application GUI
├── PluginProcessor.h/cpp  - Plugin audio processing
├── PluginEditor.h         - Plugin GUI (ready for completion)
└── Main.cpp               - Application entry point
```

## Building

**Current Standalone:**
```bash
cd Builds/LinuxMakefile
make CONFIG=Release -j$(nproc)
./build/solv
```

**Future Plugin:**
```bash
# After Projucer regeneration
make CONFIG=Release VST=1 VST3=1 LV2=1 -j$(nproc)
```

## Usage Tips

- **Keyboard Shortcuts:** Use `awsedftgyhujkolp;'` for quick note entry
- **Mouse Play:** Click keyboard keys or drag across them
- **Parameter Changes:** All parameters update in real-time
- **Effects:** Toggle delay/reverb with enable buttons
- **MIDI:** Connect any MIDI controller for full keyboard range

🎹 The synthesizer is fully functional as a standalone application and ready for plugin conversion!
