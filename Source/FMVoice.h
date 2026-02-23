#pragma once

#include <JuceHeader.h>

//==============================================================================
// FM Operator - single oscillator in the FM chain
class FMOperator
{
public:
    FMOperator() = default;
    
    void prepare(double newSampleRate)
    {
        sampleRate = newSampleRate;
        phase = 0.0;
    }
    
    float getNextSample(float frequency, float modulation = 0.0f)
    {
        const auto phaseIncrement = frequency / sampleRate;
        phase += phaseIncrement;
        
        while (phase >= 1.0)
            phase -= 1.0;
        while (phase < 0.0)
            phase += 1.0;
        
        // Apply phase modulation (modulation is already scaled by modulation index)
        auto modulatedPhase = phase + modulation;
            
        return std::sin(modulatedPhase * juce::MathConstants<float>::twoPi) * level;
    }
    
    void setLevel(float newLevel) { level = newLevel; }
    void reset() { phase = 0.0; }
    
private:
    double sampleRate = 44100.0;
    double phase = 0.0;
    float level = 1.0f;
};

//==============================================================================
// FM Synthesizer Voice - 4 operator FM synthesis
class FMVoice : public juce::SynthesiserVoice
{
public:
    using juce::SynthesiserVoice::renderNextBlock;
    
    FMVoice()
    {
        envelope.setParameters({0.01f, 0.1f, 0.8f, 0.5f}); // ADSR
    }
    
    bool canPlaySound(juce::SynthesiserSound* sound) override
    {
        return sound != nullptr;
    }
    
    void startNote(int midiNoteNumber, float velocity, 
                   juce::SynthesiserSound*, int) override
    {
        currentNoteNumber = midiNoteNumber;
        frequency = juce::MidiMessage::getMidiNoteInHertz(midiNoteNumber);
        velocity_ = velocity;
        
        for (auto& op : operators)
            op.reset();
            
        envelope.noteOn();
        filter.reset();
    }
    
    void stopNote(float, bool allowTailOff) override
    {
        envelope.noteOff();
        
        if (!allowTailOff)
            clearCurrentNote();
    }
    
    void pitchWheelMoved(int) override {}
    void controllerMoved(int, int) override {}
    
    void renderNextBlock(juce::AudioBuffer<float>& outputBuffer,
                        int startSample, int numSamples) override
    {
        if (!isVoiceActive())
            return;
            
        while (--numSamples >= 0)
        {
            // 4-operator FM algorithm (4 -> 3 -> 2 -> 1)
            auto mod4 = operators[3].getNextSample(frequency * ratios[3]);
            auto mod3 = operators[2].getNextSample(frequency * ratios[2], 
                                                   mod4 * modIndices[2]);
            auto mod2 = operators[1].getNextSample(frequency * ratios[1], 
                                                   mod3 * modIndices[1]);
            auto carrier = operators[0].getNextSample(frequency * ratios[0], 
                                                      mod2 * modIndices[0]);
            
            // Apply envelope
            auto env = envelope.getNextSample();
            auto sample = carrier * env * velocity_ * masterGain;
            
            // Apply filter
            if (filterEnabled)
                sample = filter.processSample(0, sample);
            
            // Add to output
            for (int ch = 0; ch < outputBuffer.getNumChannels(); ++ch)
                outputBuffer.addSample(ch, startSample, sample);
                
            ++startSample;
            
            // Check if note should stop
            if (!envelope.isActive())
                clearCurrentNote();
        }
    }
    
    void prepareToPlay(double sampleRate, int)
    {
        for (auto& op : operators)
            op.prepare(sampleRate);
            
        envelope.setSampleRate(sampleRate);
        
        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sampleRate;
        spec.maximumBlockSize = 512;
        spec.numChannels = 1;
        
        filter.prepare(spec);
        filter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        filter.setCutoffFrequency(2000.0f);
        filter.setResonance(0.7f);
    }
    
    // Parameter setters
    void setOperatorLevel(int opIndex, float level)
    {
        if (opIndex >= 0 && opIndex < 4)
            operators[static_cast<size_t>(opIndex)].setLevel(level);
    }
    
    void setOperatorRatio(int opIndex, float ratio)
    {
        if (opIndex >= 0 && opIndex < 4)
            ratios[static_cast<size_t>(opIndex)] = ratio;
    }
    
    void setModulationIndex(int opIndex, float index)
    {
        if (opIndex >= 0 && opIndex < 4)
            modIndices[static_cast<size_t>(opIndex)] = index;
    }
    
    void setEnvelopeParams(float attack, float decay, float sustain, float release)
    {
        envelope.setParameters({attack, decay, sustain, release});
    }
    
    void setFilterCutoff(float cutoff)
    {
        filter.setCutoffFrequency(cutoff);
    }
    
    void setFilterResonance(float resonance)
    {
        filter.setResonance(resonance);
    }
    
    void setFilterEnabled(bool enabled)
    {
        filterEnabled = enabled;
    }
    
private:
    std::array<FMOperator, 4> operators;
    std::array<float, 4> ratios = {1.0f, 1.0f, 1.0f, 1.0f};  // Frequency ratios
    std::array<float, 4> modIndices = {2.0f, 0.0f, 0.0f, 0.0f}; // Modulation amounts
    
    juce::ADSR envelope;
    juce::dsp::StateVariableTPTFilter<float> filter;
    
    float frequency = 440.0f;
    float velocity_ = 1.0f;
    float masterGain = 0.3f;
    bool filterEnabled = true;
    int currentNoteNumber = -1;
};

//==============================================================================
// Simple sound class for the synthesiser
class FMSound : public juce::SynthesiserSound
{
public:
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};
