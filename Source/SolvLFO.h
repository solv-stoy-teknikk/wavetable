#pragma once

#include <JuceHeader.h>
#include "SyncUtils.h"

//==============================================================================
/** LFO waveform shapes. */
enum class LFOShape { Sine, Triangle, Saw, Square, NumShapes };

inline juce::String lfoShapeToString(LFOShape s)
{
    switch (s)
    {
        case LFOShape::Sine:     return "Sine";
        case LFOShape::Triangle: return "Triangle";
        case LFOShape::Saw:      return "Saw";
        case LFOShape::Square:   return "Square";
        case LFOShape::NumShapes: break;
        default:                 break;
    }
    return "Sine";
}

//==============================================================================
/** LFO modulation targets. */
enum class LFOTarget
{
    None,
    Op1Level, Op1Ratio, Op1ModIndex,
    Op2Level, Op2Ratio, Op2ModIndex,
    Op3Level, Op3Ratio, Op3ModIndex,
    Op4Level, Op4Ratio, Op4ModIndex,
    FilterCutoff, FilterResonance,
    DelayTime, DelayFeedback, DelayMix,
    ReverbMix,
    NumTargets
};

inline juce::String lfoTargetToString(LFOTarget t)
{
    switch (t)
    {
        case LFOTarget::None:            return "None";
        case LFOTarget::Op1Level:        return "Op1 Level";
        case LFOTarget::Op1Ratio:        return "Op1 Ratio";
        case LFOTarget::Op1ModIndex:     return "Op1 Mod";
        case LFOTarget::Op2Level:        return "Op2 Level";
        case LFOTarget::Op2Ratio:        return "Op2 Ratio";
        case LFOTarget::Op2ModIndex:     return "Op2 Mod";
        case LFOTarget::Op3Level:        return "Op3 Level";
        case LFOTarget::Op3Ratio:        return "Op3 Ratio";
        case LFOTarget::Op3ModIndex:     return "Op3 Mod";
        case LFOTarget::Op4Level:        return "Op4 Level";
        case LFOTarget::Op4Ratio:        return "Op4 Ratio";
        case LFOTarget::Op4ModIndex:     return "Op4 Mod";
        case LFOTarget::FilterCutoff:    return "Flt Cutoff";
        case LFOTarget::FilterResonance: return "Flt Reso";
        case LFOTarget::DelayTime:       return "Dly Time";
        case LFOTarget::DelayFeedback:   return "Dly Fdbk";
        case LFOTarget::DelayMix:        return "Dly Mix";
        case LFOTarget::ReverbMix:       return "Rev Mix";
        case LFOTarget::NumTargets:      break;
        default:                         break;
    }
    return "None";
}

//==============================================================================
/** Simple LFO engine with tempo-syncable rate. */
class SolvLFO
{
public:
    SolvLFO() = default;

    void setShape(LFOShape s)       { shape = s; }
    void setRate(float hz)           { rateHz = juce::jlimit(0.01f, 50.0f, hz); }
    void setTempoSync(bool sync)     { tempoSynced = sync; }
    void setNoteLength(NoteLength n) { noteLength = n; }
    void setDepth(float d)           { depth = juce::jlimit(0.0f, 1.0f, d); }
    void setEnabled(bool e)          { enabled = e; }
    void setTarget(LFOTarget t)      { target = t; }
    void setBPM(float bpm)           { currentBPM = juce::jlimit(20.0f, 300.0f, bpm); }

    LFOShape  getShape()      const { return shape; }
    float     getRate()       const { return rateHz; }
    bool      isTempoSynced() const { return tempoSynced; }
    NoteLength getNoteLength() const { return noteLength; }
    float     getDepth()      const { return depth; }
    bool      isEnabled()     const { return enabled; }
    LFOTarget getTarget()     const { return target; }
    float     getBPM()        const { return currentBPM; }
    float     getPhase()      const { return phase; }

    /** Advance the LFO by deltaSeconds and return a bipolar value
        in the range [0, 1], with 0.5 representing "centre" / no modulation. */
    float tick(float deltaSeconds)
    {
        if (!enabled)
            return 0.5f;

        float actualRate = tempoSynced ? noteLengthToHz(noteLength, currentBPM) : rateHz;
        phase += actualRate * deltaSeconds;
        while (phase >= 1.0f) phase -= 1.0f;

        float raw = 0.0f;
        switch (shape)
        {
            case LFOShape::Sine:
                raw = 0.5f + 0.5f * std::sin(phase * juce::MathConstants<float>::twoPi);
                break;
            case LFOShape::Triangle:
                raw = phase < 0.5f ? phase * 2.0f : 2.0f - phase * 2.0f;
                break;
            case LFOShape::Saw:
                raw = 1.0f - phase;   // descending saw
                break;
            case LFOShape::Square:
                raw = phase < 0.5f ? 1.0f : 0.0f;
                break;
            case LFOShape::NumShapes:
            default:
                raw = 0.5f;
        }

        // depth=0 → always 0.5 (centre); depth=1 → full range
        return 0.5f + (raw - 0.5f) * depth;
    }

    /** Map an LFO output [0,1] to a parameter range [minVal, maxVal]. */
    static float applyToRange(float lfoValue, float minVal, float maxVal)
    {
        return minVal + lfoValue * (maxVal - minVal);
    }

    /** Reset phase to zero. */
    void reset() { phase = 0.0f; }

private:
    LFOShape   shape       = LFOShape::Sine;
    float      rateHz      = 1.0f;
    bool       tempoSynced = false;
    NoteLength noteLength  = NoteLength::Quarter;
    float      depth       = 0.5f;
    bool       enabled     = false;
    LFOTarget  target      = LFOTarget::None;
    float      currentBPM  = 120.0f;
    float      phase       = 0.0f;
};
