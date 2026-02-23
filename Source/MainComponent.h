#pragma once

#include <JuceHeader.h>
#include <map>
#include "SynthAudioEngine.h"
#include "SoftKeyboard.h"
#include "ADSRDisplay.h"
#include "LevelMeter.h"
#include "WavetablePanel.h"
#include "WavetableVoice.h"
#include "SolvLookAndFeel.h"
#include "SolvLFO.h"
#include "PresetManager.h"

//==============================================================================
class MainComponent  : public juce::Component,
                       public juce::Timer,
                       private juce::AudioIODeviceCallback
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    void setupGUI();
    void setupAudio();
    void captureLFOBase();
    void shutdownAudio();
    void updateParameters();
    void updateAudioStatus();

    void showIRMenu();
    void browseForImpulseResponse();
    void loadImpulseResponse(const juce::File& file);

    // Presets
    void savePreset();
    void loadPreset();
    juce::StringPairArray collectParameters();
    void applyParameters(const juce::StringPairArray& params);

    void audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                         int numInputChannels,
                                         float* const* outputChannelData,
                                         int numOutputChannels,
                                         int numSamples,
                                         const juce::AudioIODeviceCallbackContext& context) override;

    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;

    // Custom LookAndFeel
    std::unique_ptr<SolvLookAndFeel> solvLookAndFeel;

    SynthAudioEngine synthEngine;
    juce::AudioDeviceManager deviceManager;
    juce::MidiKeyboardState keyboardState;
    std::unique_ptr<SoftKeyboard> softKeyboard;
    juce::AudioBuffer<float> audioBuffer;

    // Wavetable oscillator panels
    std::array<std::unique_ptr<WavetablePanel>, 2> oscPanels;
    std::unique_ptr<UnisonPanel> unisonPanel;

    // Envelope
    std::unique_ptr<juce::Slider> attackSlider;
    std::unique_ptr<juce::Slider> decaySlider;
    std::unique_ptr<juce::Slider> sustainSlider;
    std::unique_ptr<juce::Slider> releaseSlider;
    std::unique_ptr<juce::Label> envLabel;
    std::unique_ptr<ADSRDisplay> adsrDisplay;
    std::unique_ptr<juce::ToggleButton> envSyncButton;
    std::unique_ptr<juce::ComboBox> attackNoteLengthBox;
    std::unique_ptr<juce::ComboBox> decayNoteLengthBox;
    std::unique_ptr<juce::ComboBox> releaseNoteLengthBox;

    // Filter
    std::unique_ptr<juce::Slider> filterCutoffSlider;
    std::unique_ptr<juce::Slider> filterResSlider;
    std::unique_ptr<juce::ToggleButton> filterEnableButton;
    std::unique_ptr<juce::Label> filterLabel;

    // Delay
    std::unique_ptr<juce::Slider> delayTimeSlider;
    std::unique_ptr<juce::Slider> delayFeedbackSlider;
    std::unique_ptr<juce::Slider> delayMixSlider;
    std::unique_ptr<juce::Slider> delayModDepthSlider;
    std::unique_ptr<juce::Slider> delayModRateSlider;
    std::unique_ptr<juce::ToggleButton> delayEnableButton;
    std::unique_ptr<juce::Label> delayLabel;
    std::unique_ptr<juce::ToggleButton> delaySyncButton;
    std::unique_ptr<juce::ComboBox> delayNoteLengthBox;

    // Reverb
    std::unique_ptr<juce::Slider> reverbMixSlider;
    std::unique_ptr<juce::Slider> reverbRoomSizeSlider;
    std::unique_ptr<juce::Slider> reverbDampingSlider;
    std::unique_ptr<juce::Slider> reverbEarlyReflSlider;
    std::unique_ptr<juce::Slider> reverbDecayTimeSlider;
    std::unique_ptr<juce::ToggleButton> reverbEnableButton;
    std::unique_ptr<juce::TextButton> loadIRButton;
    std::unique_ptr<juce::Label> reverbLabel;

    // LFO
    std::unique_ptr<juce::Label> lfoLabel;
    std::unique_ptr<juce::ToggleButton> lfoEnableButton;
    std::unique_ptr<juce::ComboBox> lfoShapeBox;
    std::unique_ptr<juce::Slider> lfoRateSlider;
    std::unique_ptr<juce::ToggleButton> lfoSyncButton;
    std::unique_ptr<juce::ComboBox> lfoNoteLengthBox;
    std::unique_ptr<juce::ComboBox> lfoTargetBox;
    std::unique_ptr<juce::Slider> lfoDepthSlider;
    SolvLFO lfo;
    float lfoBaseNorm = 0.5f;

    // Title bar
    std::unique_ptr<juce::Label> titleLabel;
    std::unique_ptr<juce::Label> audioStatusLabel;
    std::unique_ptr<LevelMeter> levelMeter;
    std::unique_ptr<juce::Slider> bpmSlider;
    std::unique_ptr<juce::TextButton> savePresetButton;
    std::unique_ptr<juce::TextButton> loadPresetButton;
    std::atomic<float> leftLevel{0.0f};
    std::atomic<float> rightLevel{0.0f};
    float currentBPM = 120.0f;

    // Audio device
    std::unique_ptr<juce::ComboBox> audioDeviceSelector;
    std::unique_ptr<juce::Label> audioDeviceLabel;
    juce::StringArray availableDeviceNames;
    juce::StringArray availableDeviceTypes;

    std::unique_ptr<juce::FileChooser> fileChooser;
    std::map<int, juce::File> irFileMap;

    void audioDeviceChanged();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};