#pragma once

#include <JuceHeader.h>
#include "WavetableVoice.h"

//==============================================================================
// Analog-style delay with feedback and modulation
class AnalogDelay
{
public:
    AnalogDelay()
    {
        delayLine.setMaximumDelayInSamples(static_cast<int>(192000 * 2.0)); // 2 sec max at 192kHz
    }
    
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        delayLine.prepare(spec);
        delayLine.reset();
        
        lowpass.prepare(spec);
        lowpass.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        lowpass.setCutoffFrequency(4000.0f);
        
        lfo.prepare(spec);
        lfo.initialise([](float x) { return std::sin(x); });
        lfo.setFrequency(0.5f);
    }
    
    void reset()
    {
        delayLine.reset();
        lowpass.reset();
    }
    
    float processSample(float input)
    {
        // Get modulated delay time
        auto lfoValue = lfo.processSample(0.0f) * modDepth;
        auto delayTimeSamples = (delayTime * sampleRate / 1000.0f) * (1.0f + lfoValue);
        delayLine.setDelay(delayTimeSamples);
        
        // Read delayed sample
        auto delayed = delayLine.popSample(0);
        
        // Apply filtering for analog character
        delayed = lowpass.processSample(0, delayed);
        
        // Add feedback
        auto feedbackSample = input + delayed * feedback;
        delayLine.pushSample(0, feedbackSample);
        
        // Mix wet/dry
        return input * (1.0f - mix) + delayed * mix;
    }
    
    void setDelayTime(float timeMs) { delayTime = timeMs; }
    void setFeedback(float fb) { feedback = juce::jlimit(0.0f, 0.95f, fb); }
    void setMix(float m) { mix = juce::jlimit(0.0f, 1.0f, m); }
    void setModDepth(float depth) { modDepth = depth; }
    void setModRate(float rate) { lfo.setFrequency(rate); }
    
private:
    juce::dsp::DelayLine<float> delayLine;
    juce::dsp::StateVariableTPTFilter<float> lowpass;
    juce::dsp::Oscillator<float> lfo;
    
    double sampleRate = 44100.0;
    float delayTime = 250.0f;  // ms
    float feedback = 0.5f;
    float mix = 0.3f;
    float modDepth = 0.02f;
};

//==============================================================================
// Audio Engine combining FM synth, delay, and reverb
class SynthAudioEngine
{
public:
    SynthAudioEngine()
    {
        // Add 8 voices to the synthesizer
        for (int i = 0; i < 8; ++i)
            synth.addVoice(new WavetableVoice());
            
        synth.addSound(new WavetableSound());
    }
    
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        synth.setCurrentPlaybackSampleRate(spec.sampleRate);
        
        // Prepare each voice
        for (int i = 0; i < synth.getNumVoices(); ++i)
        {
            if (auto* voice = dynamic_cast<WavetableVoice*>(synth.getVoice(i)))
                voice->prepareToPlay(spec.sampleRate, static_cast<int>(spec.maximumBlockSize));
        }
        
        // Prepare effects
        delayL.prepare(spec);
        delayR.prepare(spec);

        // Algorithmic reverb (Freeverb)
        algorithmicReverb.setSampleRate(spec.sampleRate);
        algorithmicReverb.reset();
        pushAlgorithmicParams();

        // Convolution (used only when a real IR file is loaded)
        convolution.prepare(spec);

        // Pre-allocate dry buffer for convolution wet/dry path
        dryBuffer.setSize(static_cast<int>(spec.numChannels),
                          static_cast<int>(spec.maximumBlockSize));
    }
    
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
    {
        // Render synth
        synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());
        
        // Process through delay (stereo)
        if (delayEnabled)
        {
            auto* leftChannel = buffer.getWritePointer(0);
            auto* rightChannel = buffer.getWritePointer(1);
            
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                leftChannel[i] = delayL.processSample(leftChannel[i]);
                rightChannel[i] = delayR.processSample(rightChannel[i]);
            }
        }
        
        // Process through reverb
        if (reverbEnabled)
        {
            const int numSamples  = buffer.getNumSamples();
            const int numChannels = buffer.getNumChannels();

            if (usingConvolution)
            {
                // File IR path: manual wet/dry mix around convolution
                const int copyChannels = juce::jmin(numChannels, dryBuffer.getNumChannels());
                for (int ch = 0; ch < copyChannels; ++ch)
                    dryBuffer.copyFrom(ch, 0, buffer, ch, 0, numSamples);

                juce::dsp::AudioBlock<float> block(buffer);
                juce::dsp::ProcessContextReplacing<float> context(block);
                convolution.process(context);

                for (int ch = 0; ch < copyChannels; ++ch)
                {
                    auto* wet = buffer.getWritePointer(ch);
                    const auto* dry = dryBuffer.getReadPointer(ch);
                    for (int i = 0; i < numSamples; ++i)
                        wet[i] = dry[i] * (1.0f - reverbMix) + wet[i] * reverbMix;
                }
            }
            else
            {
                // Algorithmic Freeverb path: wet/dry handled internally
                if (numChannels >= 2)
                    algorithmicReverb.processStereo(buffer.getWritePointer(0),
                                                    buffer.getWritePointer(1),
                                                    numSamples);
                else if (numChannels == 1)
                    algorithmicReverb.processMono(buffer.getWritePointer(0), numSamples);
            }
        }
    }
    
    void reset()
    {
        synth.allNotesOff(0, false);
        delayL.reset();
        delayR.reset();
    }
    
    int getNumActiveVoices() const
    {
        int count = 0;
        for (int i = 0; i < synth.getNumVoices(); ++i)
        {
            if (synth.getVoice(i)->isVoiceActive())
                count++;
        }
        return count;
    }
    
    // Synth parameter access
    void setVoiceParameter(int voiceIndex, const std::function<void(WavetableVoice*)>& func)
    {
        if (auto* voice = dynamic_cast<WavetableVoice*>(synth.getVoice(voiceIndex)))
            func(voice);
    }
    
    void setAllVoices(const std::function<void(WavetableVoice*)>& func)
    {
        for (int i = 0; i < synth.getNumVoices(); ++i)
        {
            if (auto* voice = dynamic_cast<WavetableVoice*>(synth.getVoice(i)))
                func(voice);
        }
    }
    
    // Delay parameters
    void setDelayTime(float timeMs)
    {
        delayL.setDelayTime(timeMs);
        delayR.setDelayTime(timeMs * 1.05f); // Slight stereo offset
    }
    
    void setDelayFeedback(float feedback)
    {
        delayL.setFeedback(feedback);
        delayR.setFeedback(feedback);
    }
    
    void setDelayMix(float mix)
    {
        delayL.setMix(mix);
        delayR.setMix(mix);
    }
    
    void setDelayModulation(float depth, float rate)
    {
        delayL.setModDepth(depth);
        delayL.setModRate(rate);
        delayR.setModDepth(depth * 0.95f);
        delayR.setModRate(rate * 1.05f);
    }
    
    void setDelayEnabled(bool enabled) { delayEnabled = enabled; }
    
    // Reverb parameters
    void setReverbMix(float mix)
    {
        reverbMix = juce::jlimit(0.0f, 1.0f, mix);
        pushAlgorithmicParams();
    }
    void setReverbEnabled(bool enabled) { reverbEnabled = enabled; }
    
    // Load custom IR — switches to convolution mode until params are touched
    void loadImpulseResponse(const juce::File& file, double sampleRate)
    {
        juce::AudioFormatManager formatManager;
        formatManager.registerBasicFormats();
        
        std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
        
        if (reader != nullptr)
        {
            juce::AudioBuffer<float> irBuffer(static_cast<int>(reader->numChannels), 
                                             static_cast<int>(reader->lengthInSamples));
            reader->read(&irBuffer, 0, static_cast<int>(reader->lengthInSamples), 0, true, true);
            
            convolution.loadImpulseResponse(std::move(irBuffer),
                                          sampleRate,
                                          juce::dsp::Convolution::Stereo::yes,
                                          juce::dsp::Convolution::Trim::yes,
                                          juce::dsp::Convolution::Normalise::yes);
            usingConvolution = true;
        }
    }
    
    void setReverbRoomSize(float v)
    {
        reverbRoomSize = juce::jlimit(0.0f, 1.0f, v);
        usingConvolution = false;
        pushAlgorithmicParams();
    }
    void setReverbDamping(float v)
    {
        reverbDamping = juce::jlimit(0.0f, 1.0f, v);
        usingConvolution = false;
        pushAlgorithmicParams();
    }
    void setReverbEarlyReflections(float v)
    {
        reverbEarlyReflections = juce::jlimit(0.0f, 1.0f, v);
        usingConvolution = false;
        pushAlgorithmicParams();
    }
    void setReverbDecayTime(float v)
    {
        reverbDecayTime = juce::jlimit(0.5f, 8.0f, v);
        usingConvolution = false;
        pushAlgorithmicParams();
    }

    /** No-op kept for ABI compatibility with editor timer callback. */
    void flushIRIfDirty() {}

private:
    /** Push current reverb parameter state into juce::Reverb.
     *
     *  Parameter mapping:
     *   roomSize  + decayTime → params.roomSize  (decayTime extends the range)
     *   damping             → params.damping
     *   earlyRefl           → params.width       (stereo spread)
     *   mix                 → params.wetLevel / dryLevel
     */
    void pushAlgorithmicParams()
    {
        juce::Reverb::Parameters params;
        // Decay time (0.5–8 s) is mapped onto the upper half of the roomSize
        // range so that short decay ≈ small room and long decay ≈ large hall.
        params.roomSize   = juce::jlimit(0.0f, 0.99f,
                                reverbRoomSize * 0.5f
                                + juce::jmap(reverbDecayTime, 0.5f, 8.0f, 0.0f, 0.49f));
        params.damping    = reverbDamping;
        params.wetLevel   = reverbMix;
        params.dryLevel   = 1.0f - reverbMix;
        params.width      = reverbEarlyReflections;  // repurposed as stereo width
        params.freezeMode = 0.0f;
        algorithmicReverb.setParameters(params);
    }

    juce::Synthesiser synth;
    AnalogDelay delayL, delayR;

    juce::Reverb          algorithmicReverb;         // Freeverb — always available
    juce::dsp::Convolution convolution;              // used only for file-loaded IRs
    bool usingConvolution = false;

    juce::AudioBuffer<float> dryBuffer;  // pre-allocated for convolution path

    bool  delayEnabled  = false;
    bool  reverbEnabled = false;
    float reverbMix              = 0.3f;
    float reverbRoomSize         = 0.5f;
    float reverbDamping          = 0.5f;
    float reverbEarlyReflections = 0.5f;
    float reverbDecayTime        = 1.5f;
};
