#pragma once

#include <JuceHeader.h>
#include <array>
#include <vector>
#include <cmath>

//==============================================================================
/**
    Standard wavetable shapes built at compile-/init-time.
    Each table is a single cycle of 2048 samples.
*/
class WavetableData
{
public:
    static constexpr int kTableSize = 2048;

    enum class Shape
    {
        Sine,
        Triangle,
        Saw,
        Square,
        Pulse25,     // 25 % duty
        SuperSaw,    // band-limited additive saw with extra harmonics
        Organ,       // additive organ-like spectrum
        Digital,     // every-other-harmonic square-ish
        Warm,        // sine + a few low harmonics with roll-off
        Harsh,       // lots of harmonics with slow roll-off
        NumShapes
    };

    static juce::String shapeToString(Shape s)
    {
        switch (s)
        {
            case Shape::Sine:      return "Sine";
            case Shape::Triangle:  return "Triangle";
            case Shape::Saw:       return "Saw";
            case Shape::Square:    return "Square";
            case Shape::Pulse25:   return "Pulse 25%";
            case Shape::SuperSaw:  return "Super Saw";
            case Shape::Organ:     return "Organ";
            case Shape::Digital:   return "Digital";
            case Shape::Warm:      return "Warm";
            case Shape::Harsh:     return "Harsh";
            case Shape::NumShapes:
            default:               return "Sine";
        }
    }

    /** Build all built-in wavetables (call once at startup). */
    static void initialise()
    {
        if (initialised)
            return;

        tables.resize(static_cast<size_t>(Shape::NumShapes));

        for (int s = 0; s < static_cast<int>(Shape::NumShapes); ++s)
            buildTable(static_cast<Shape>(s), tables[static_cast<size_t>(s)]);

        initialised = true;
    }

    /** Get a pointer to the wavetable for a shape. */
    static const std::vector<float>& getTable(Shape s)
    {
        initialise();
        return tables[static_cast<size_t>(s)];
    }

    /** Get size of each table. */
    static int getTableSize() { return kTableSize; }

    /** Get number of built-in shapes. */
    static int getNumShapes() { return static_cast<int>(Shape::NumShapes); }

private:
    static inline bool initialised = false;
    static inline std::vector<std::vector<float>> tables;

    static void buildTable(Shape shape, std::vector<float>& table)
    {
        table.resize(static_cast<size_t>(kTableSize));
        const float twoPi = juce::MathConstants<float>::twoPi;

        switch (shape)
        {
            case Shape::Sine:
                for (int i = 0; i < kTableSize; ++i)
                    table[static_cast<size_t>(i)] = std::sin(twoPi * static_cast<float>(i) / kTableSize);
                break;

            case Shape::Triangle:
                buildAdditive(table, [](int h) { return (h % 2 == 0) ? 0.0f : (((h / 2) % 2 == 0) ? 1.0f : -1.0f) / static_cast<float>(h * h); }, 64);
                break;

            case Shape::Saw:
                buildAdditive(table, [](int h) { return ((h % 2 == 0) ? -1.0f : 1.0f) / static_cast<float>(h); }, 128);
                break;

            case Shape::Square:
                buildAdditive(table, [](int h) { return (h % 2 == 0) ? 0.0f : 1.0f / static_cast<float>(h); }, 128);
                break;

            case Shape::Pulse25:
            {
                // 25% duty cycle pulse via additive
                for (int i = 0; i < kTableSize; ++i)
                {
                    float v = 0.0f;
                    for (int h = 1; h <= 128; ++h)
                    {
                        float phase = twoPi * h * static_cast<float>(i) / kTableSize;
                        // Fourier series for pulse wave with duty D: (2/hπ) sin(hπD) sin(h·phase)
                        float duty = 0.25f;
                        v += (2.0f / (h * juce::MathConstants<float>::pi)) * std::sin(h * juce::MathConstants<float>::pi * duty) * std::sin(phase);
                    }
                    table[static_cast<size_t>(i)] = v;
                }
                normalise(table);
                break;
            }

            case Shape::SuperSaw:
                buildAdditive(table, [](int h) { return 1.0f / static_cast<float>(h); }, 256);
                break;

            case Shape::Organ:
            {
                // Drawbar organ: 16', 8', 5 1/3', 4', 2 2/3', 2', 1 3/5', 1 1/3', 1'
                const float drawbars[] = { 1.0f, 0.8f, 0.6f, 0.5f, 0.3f, 0.4f, 0.2f, 0.1f, 0.05f };
                const int harmonics[]  = { 1, 2, 3, 4, 6, 8, 10, 12, 16 };
                for (int i = 0; i < kTableSize; ++i)
                {
                    float v = 0.0f;
                    for (int d = 0; d < 9; ++d)
                        v += drawbars[d] * std::sin(twoPi * harmonics[d] * static_cast<float>(i) / kTableSize);
                    table[static_cast<size_t>(i)] = v;
                }
                normalise(table);
                break;
            }

            case Shape::Digital:
                // Only odd harmonics, flat amplitude
                buildAdditive(table, [](int h) { return (h % 2 == 0) ? 0.0f : 1.0f / std::sqrt(static_cast<float>(h)); }, 64);
                break;

            case Shape::Warm:
                // Fundamental + gentle harmonics
                buildAdditive(table, [](int h) { return 1.0f / std::pow(static_cast<float>(h), 2.0f); }, 16);
                break;

            case Shape::Harsh:
                buildAdditive(table, [](int h) { return 1.0f / std::pow(static_cast<float>(h), 0.5f); }, 256);
                break;

            case Shape::NumShapes:
            default:
                for (int i = 0; i < kTableSize; ++i)
                    table[static_cast<size_t>(i)] = std::sin(twoPi * static_cast<float>(i) / kTableSize);
                break;
        }
    }

    /** Build a wavetable from additive harmonics using a coefficient function. */
    template <typename CoeffFunc>
    static void buildAdditive(std::vector<float>& table, CoeffFunc coeffFunc, int numHarmonics)
    {
        const float twoPi = juce::MathConstants<float>::twoPi;
        for (int i = 0; i < kTableSize; ++i)
        {
            float v = 0.0f;
            for (int h = 1; h <= numHarmonics; ++h)
                v += coeffFunc(h) * std::sin(twoPi * h * static_cast<float>(i) / kTableSize);
            table[static_cast<size_t>(i)] = v;
        }
        normalise(table);
    }

    static void normalise(std::vector<float>& table)
    {
        float peak = 0.0f;
        for (auto v : table)
            peak = std::max(peak, std::abs(v));
        if (peak > 0.0f)
            for (auto& v : table)
                v /= peak;
    }
};

//==============================================================================
/**
    A single wavetable oscillator with morphing between two shapes.
    Uses linear interpolation for both table lookup and morphing.
*/
class WavetableOscillator
{
public:
    WavetableOscillator() = default;

    void prepare(double newSampleRate)
    {
        sampleRate = newSampleRate;
        phase = 0.0;
    }

    /** Set the primary waveform shape. */
    void setShape(WavetableData::Shape s) { shapeA = s; }

    /** Set the secondary waveform shape for morphing. */
    void setMorphTarget(WavetableData::Shape s) { shapeB = s; }

    /** Set morph position: 0 = fully shapeA, 1 = fully shapeB. */
    void setMorphPosition(float pos) { morphPos = juce::jlimit(0.0f, 1.0f, pos); }

    /** Set the level (amplitude) of this oscillator. */
    void setLevel(float newLevel) { level = newLevel; }

    /** Set the frequency ratio / multiplier. */
    void setRatio(float newRatio) { ratio = newRatio; }

    /** Set detune in cents. */
    void setDetune(float cents) { detuneCents = cents; }

    float getNextSample(float frequency)
    {
        WavetableData::initialise();
        const auto& tableA = WavetableData::getTable(shapeA);
        const auto& tableB = WavetableData::getTable(shapeB);
        const int tableSize = WavetableData::getTableSize();

        // Apply ratio and detune
        float detuneMultiplier = std::pow(2.0f, detuneCents / 1200.0f);
        float actualFreq = frequency * ratio * detuneMultiplier;

        const float phaseIncrement = static_cast<float>(actualFreq / sampleRate);
        phase += phaseIncrement;
        while (phase >= 1.0f) phase -= 1.0f;
        while (phase < 0.0f) phase += 1.0f;

        // Linear interpolation lookup
        float indexF = phase * tableSize;
        int index0 = static_cast<int>(indexF);
        int index1 = (index0 + 1) % tableSize;
        float frac = indexF - index0;

        float sampleA = tableA[static_cast<size_t>(index0)] * (1.0f - frac) + tableA[static_cast<size_t>(index1)] * frac;
        float sampleB = tableB[static_cast<size_t>(index0)] * (1.0f - frac) + tableB[static_cast<size_t>(index1)] * frac;

        // Morph between the two shapes
        float sample = sampleA * (1.0f - morphPos) + sampleB * morphPos;

        return sample * level;
    }

    void reset() { phase = 0.0f; }

private:
    double sampleRate = 44100.0;
    float phase = 0.0f;
    float level = 1.0f;
    float ratio = 1.0f;
    float detuneCents = 0.0f;
    float morphPos = 0.0f;
    WavetableData::Shape shapeA = WavetableData::Shape::Saw;
    WavetableData::Shape shapeB = WavetableData::Shape::Square;
};

//==============================================================================
/**
    Wavetable synthesizer voice — 2 wavetable oscillators with unison,
    morph, envelope, and filter. Replaces FMVoice.
*/
class WavetableVoice : public juce::SynthesiserVoice
{
public:
    using juce::SynthesiserVoice::renderNextBlock;

    static constexpr int kNumOscillators = 2;
    static constexpr int kMaxUnison = 7;

    WavetableVoice()
    {
        WavetableData::initialise();
        envelope.setParameters({0.01f, 0.1f, 0.8f, 0.5f});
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

        for (auto& osc : oscillatorsA)
            osc.reset();
        for (auto& osc : oscillatorsB)
            osc.reset();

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
            float sample = 0.0f;

            // Oscillator A — with unison
            float oscASum = 0.0f;
            for (int u = 0; u < unisonCount; ++u)
                oscASum += oscillatorsA[static_cast<size_t>(u)].getNextSample(frequency);
            oscASum /= static_cast<float>(unisonCount);
            sample += oscASum * oscALevel;

            // Oscillator B — with unison
            float oscBSum = 0.0f;
            for (int u = 0; u < unisonCount; ++u)
                oscBSum += oscillatorsB[static_cast<size_t>(u)].getNextSample(frequency);
            oscBSum /= static_cast<float>(unisonCount);
            sample += oscBSum * oscBLevel;

            // Apply envelope
            auto env = envelope.getNextSample();
            sample = sample * env * velocity_ * masterGain;

            // Apply filter
            if (filterEnabled)
                sample = filter.processSample(0, sample);

            // Add to output
            for (int ch = 0; ch < outputBuffer.getNumChannels(); ++ch)
                outputBuffer.addSample(ch, startSample, sample);

            ++startSample;

            if (!envelope.isActive())
                clearCurrentNote();
        }
    }

    void prepareToPlay(double sampleRate, int)
    {
        for (auto& osc : oscillatorsA)
            osc.prepare(sampleRate);
        for (auto& osc : oscillatorsB)
            osc.prepare(sampleRate);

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

    // ── Oscillator A parameters ──
    void setOscAShape(WavetableData::Shape s)
    {
        for (auto& osc : oscillatorsA) osc.setShape(s);
    }

    void setOscAMorphTarget(WavetableData::Shape s)
    {
        for (auto& osc : oscillatorsA) osc.setMorphTarget(s);
    }

    void setOscAMorph(float pos)
    {
        for (auto& osc : oscillatorsA) osc.setMorphPosition(pos);
    }

    void setOscALevel(float level) { oscALevel = level; }

    void setOscARatio(float r)
    {
        for (auto& osc : oscillatorsA) osc.setRatio(r);
    }

    void setOscADetune(float cents)
    {
        for (auto& osc : oscillatorsA) osc.setDetune(cents);
    }

    // ── Oscillator B parameters ──
    void setOscBShape(WavetableData::Shape s)
    {
        for (auto& osc : oscillatorsB) osc.setShape(s);
    }

    void setOscBMorphTarget(WavetableData::Shape s)
    {
        for (auto& osc : oscillatorsB) osc.setMorphTarget(s);
    }

    void setOscBMorph(float pos)
    {
        for (auto& osc : oscillatorsB) osc.setMorphPosition(pos);
    }

    void setOscBLevel(float level) { oscBLevel = level; }

    void setOscBRatio(float r)
    {
        for (auto& osc : oscillatorsB) osc.setRatio(r);
    }

    void setOscBDetune(float cents)
    {
        for (auto& osc : oscillatorsB) osc.setDetune(cents);
    }

    // ── Unison ──
    void setUnisonCount(int count)
    {
        unisonCount = juce::jlimit(1, kMaxUnison, count);
        applyUnisonSpread();
    }

    void setUnisonSpread(float spread)
    {
        unisonSpreadCents = juce::jlimit(0.0f, 100.0f, spread);
        applyUnisonSpread();
    }

    // ── Shared parameters ──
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
    void applyUnisonSpread()
    {
        // Spread unison voices symmetrically around centre
        for (int u = 0; u < kMaxUnison; ++u)
        {
            float offset = 0.0f;
            if (unisonCount > 1)
            {
                float t = static_cast<float>(u) / static_cast<float>(unisonCount - 1); // 0..1
                offset = (t - 0.5f) * 2.0f * unisonSpreadCents; // -spread .. +spread
            }
            oscillatorsA[static_cast<size_t>(u)].setDetune(offset);
            oscillatorsB[static_cast<size_t>(u)].setDetune(offset);
        }
    }

    std::array<WavetableOscillator, kMaxUnison> oscillatorsA;
    std::array<WavetableOscillator, kMaxUnison> oscillatorsB;

    float oscALevel = 1.0f;
    float oscBLevel = 0.0f;

    int unisonCount = 1;
    float unisonSpreadCents = 20.0f;

    juce::ADSR envelope;
    juce::dsp::StateVariableTPTFilter<float> filter;

    float frequency = 440.0f;
    float velocity_ = 1.0f;
    float masterGain = 0.3f;
    bool filterEnabled = true;
    int currentNoteNumber = -1;
};

//==============================================================================
/** Simple sound class for the synthesiser. */
class WavetableSound : public juce::SynthesiserSound
{
public:
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};
