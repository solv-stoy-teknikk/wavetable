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
        
        // Pre-fill impulse response buffer (loaded into convolution on prepare())
        regenerateIR();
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
        
        currentSampleRate = spec.sampleRate;
        isPrepared = true;
        convolution.prepare(spec);
        regenerateIR();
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
        
        // Process through convolution reverb
        if (reverbEnabled)
        {
            // Save dry signal
            juce::AudioBuffer<float> dryBuffer;
            dryBuffer.makeCopyOf(buffer);
            
            // Process convolution (100% wet)
            juce::dsp::AudioBlock<float> block(buffer);
            juce::dsp::ProcessContextReplacing<float> context(block);
            convolution.process(context);
            
            // Mix wet/dry properly
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            {
                auto* wetChannel = buffer.getWritePointer(ch);
                auto* dryChannel = dryBuffer.getReadPointer(ch);
                
                for (int i = 0; i < buffer.getNumSamples(); ++i)
                    wetChannel[i] = dryChannel[i] * (1.0f - reverbMix) + wetChannel[i] * reverbMix;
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
    void setReverbMix(float mix) { reverbMix = mix; }
    void setReverbEnabled(bool enabled) { reverbEnabled = enabled; }
    
    // Load custom IR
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
        }
    }
    
    void setReverbRoomSize(float v)
    {
        reverbRoomSize = juce::jlimit(0.0f, 1.0f, v);
        regenerateIR();
    }
    void setReverbDamping(float v)
    {
        reverbDamping = juce::jlimit(0.0f, 1.0f, v);
        regenerateIR();
    }
    void setReverbEarlyReflections(float v)
    {
        reverbEarlyReflections = juce::jlimit(0.0f, 1.0f, v);
        regenerateIR();
    }
    void setReverbDecayTime(float v)
    {
        reverbDecayTime = juce::jlimit(0.5f, 8.0f, v);
        regenerateIR();
    }

private:
    void regenerateIR()
    {
        // IR length: 0.2 s (small room) to 3.0 s (large hall)
        const int irLength = static_cast<int>(currentSampleRate * (0.2 + reverbRoomSize * 2.8));
        if (irLength < 16) return;
        impulseResponse.setSize(2, irLength);
        impulseResponse.clear();

        juce::Random random;
        const float decayRate   = 6.0f / reverbDecayTime;
        const int   numEarly    = static_cast<int>(5 + reverbEarlyReflections * 40.0f);
        const float earlyAmp    = 0.2f + reverbEarlyReflections * 0.6f;
        const int   earlyOffset = static_cast<int>(currentSampleRate * 0.02);
        const int   earlyRange  = static_cast<int>(currentSampleRate * 0.22);
        const int   tailStart   = static_cast<int>(currentSampleRate * 0.1);

        for (int ch = 0; ch < 2; ++ch)
        {
            auto* channel = impulseResponse.getWritePointer(ch);

            // Early reflections
            for (int i = 0; i < numEarly; ++i)
            {
                int pos = earlyOffset + (earlyRange > 0 ? random.nextInt(earlyRange) : 0);
                if (pos < irLength)
                    channel[pos] = (random.nextFloat() - 0.5f) * earlyAmp;
            }

            // Diffuse tail
            for (int i = tailStart; i < irLength; ++i)
            {
                float t     = static_cast<float>(i) / static_cast<float>(irLength);
                float decay = std::exp(-decayRate * t);
                // Damping: simulate HF absorption by progressively attenuating higher time indices
                float damp  = std::pow(juce::jmax(0.001f, 1.0f - reverbDamping * 0.8f), t * 5.0f);
                channel[i]  = (random.nextFloat() - 0.5f) * decay * damp * 0.3f;
            }
        }

        if (isPrepared)
        {
            auto irCopy = impulseResponse;
            convolution.loadImpulseResponse(std::move(irCopy),
                                            currentSampleRate,
                                            juce::dsp::Convolution::Stereo::yes,
                                            juce::dsp::Convolution::Trim::yes,
                                            juce::dsp::Convolution::Normalise::yes);
        }
    }
    
    juce::Synthesiser synth;
    AnalogDelay delayL, delayR;
    juce::dsp::Convolution convolution;
    juce::AudioBuffer<float> impulseResponse;

    double currentSampleRate = 48000.0;
    bool   isPrepared        = false;

    bool  delayEnabled = false;
    bool  reverbEnabled = false;
    float reverbMix = 0.3f;
    float reverbRoomSize        = 0.5f;
    float reverbDamping         = 0.5f;
    float reverbEarlyReflections = 0.5f;
    float reverbDecayTime       = 1.5f;
};
