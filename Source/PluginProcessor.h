#pragma once

#include <JuceHeader.h>
#include "SynthAudioEngine.h"

//==============================================================================
class SolvAudioProcessor : public juce::AudioProcessor
{
public:
    //==============================================================================
    SolvAudioProcessor();
    ~SolvAudioProcessor() override;

    //==============================================================================
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock(juce::AudioBuffer<double>&, juce::MidiBuffer&) override {}

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    //==============================================================================
    SynthAudioEngine& getSynthEngine() { return synthEngine; }
    juce::MidiKeyboardState& getKeyboardState() { return keyboardState; }

    /** Current BPM from DAW transport (or manual setting). */
    float getBPM() const { return currentBPM.load(std::memory_order_relaxed); }
    void  setBPM(float bpm) { currentBPM.store(juce::jlimit(20.0f, 300.0f, bpm), std::memory_order_relaxed); }

    /** Peak output levels (updated every processBlock). */
    float getPeakLeft()  const { return peakLeft.load(std::memory_order_relaxed); }
    float getPeakRight() const { return peakRight.load(std::memory_order_relaxed); }

private:
    //==============================================================================
    SynthAudioEngine synthEngine;
    juce::MidiKeyboardState keyboardState;
    std::atomic<float> currentBPM { 120.0f };
    std::atomic<float> peakLeft  { 0.0f };
    std::atomic<float> peakRight { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SolvAudioProcessor)
};
