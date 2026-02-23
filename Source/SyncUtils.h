#pragma once

#include <JuceHeader.h>

//==============================================================================
/** Note length definitions for tempo sync. */
enum class NoteLength
{
    Whole,              // 4 beats
    HalfDotted,         // 3 beats
    Half,               // 2 beats
    QuarterDotted,      // 1.5 beats
    Quarter,            // 1 beat
    QuarterTriplet,     // 2/3 beat
    EighthDotted,       // 0.75 beats
    Eighth,             // 0.5 beats
    EighthTriplet,      // 1/3 beat
    Sixteenth,          // 0.25 beats
    SixteenthTriplet,   // 1/6 beat
    ThirtySecond,       // 0.125 beats
    TwoWhole,           // 8 beats (2/1)
    ThreeWhole,         // 12 beats (3/1)
    FourWhole,          // 16 beats (4/1)
    FiveWhole,          // 20 beats (5/1)
    SixWhole,           // 24 beats (6/1)
    SevenWhole,         // 28 beats (7/1)
    EightWhole,         // 32 beats (8/1)
    NumLengths
};

inline float noteLengthToBeats(NoteLength nl)
{
    switch (nl)
    {
        case NoteLength::Whole:             return 4.0f;
        case NoteLength::HalfDotted:        return 3.0f;
        case NoteLength::Half:              return 2.0f;
        case NoteLength::QuarterDotted:     return 1.5f;
        case NoteLength::Quarter:           return 1.0f;
        case NoteLength::QuarterTriplet:    return 2.0f / 3.0f;
        case NoteLength::EighthDotted:      return 0.75f;
        case NoteLength::Eighth:            return 0.5f;
        case NoteLength::EighthTriplet:     return 1.0f / 3.0f;
        case NoteLength::Sixteenth:         return 0.25f;
        case NoteLength::SixteenthTriplet:  return 1.0f / 6.0f;
        case NoteLength::ThirtySecond:      return 0.125f;
        case NoteLength::TwoWhole:          return 8.0f;
        case NoteLength::ThreeWhole:        return 12.0f;
        case NoteLength::FourWhole:         return 16.0f;
        case NoteLength::FiveWhole:         return 20.0f;
        case NoteLength::SixWhole:          return 24.0f;
        case NoteLength::SevenWhole:        return 28.0f;
        case NoteLength::EightWhole:        return 32.0f;
        case NoteLength::NumLengths:        break;
        default:                            break;
    }
    return 1.0f;
}

inline juce::String noteLengthToString(NoteLength nl)
{
    switch (nl)
    {
        case NoteLength::Whole:             return "1/1";
        case NoteLength::HalfDotted:        return "1/2.";
        case NoteLength::Half:              return "1/2";
        case NoteLength::QuarterDotted:     return "1/4.";
        case NoteLength::Quarter:           return "1/4";
        case NoteLength::QuarterTriplet:    return "1/4T";
        case NoteLength::EighthDotted:      return "1/8.";
        case NoteLength::Eighth:            return "1/8";
        case NoteLength::EighthTriplet:     return "1/8T";
        case NoteLength::Sixteenth:         return "1/16";
        case NoteLength::SixteenthTriplet:  return "1/16T";
        case NoteLength::ThirtySecond:      return "1/32";
        case NoteLength::TwoWhole:          return "2/1";
        case NoteLength::ThreeWhole:        return "3/1";
        case NoteLength::FourWhole:         return "4/1";
        case NoteLength::FiveWhole:         return "5/1";
        case NoteLength::SixWhole:          return "6/1";
        case NoteLength::SevenWhole:        return "7/1";
        case NoteLength::EightWhole:        return "8/1";
        case NoteLength::NumLengths:        break;
        default:                            break;
    }
    return "1/4";
}

/** Convert a note length + BPM to time in milliseconds. */
inline float noteLengthToMs(NoteLength nl, float bpm)
{
    if (bpm <= 0.0f) bpm = 120.0f;
    float msPerBeat = 60000.0f / bpm;
    return noteLengthToBeats(nl) * msPerBeat;
}

/** Convert a note length + BPM to a frequency in Hz (for LFO). */
inline float noteLengthToHz(NoteLength nl, float bpm)
{
    float ms = noteLengthToMs(nl, bpm);
    if (ms <= 0.0f) return 1.0f;
    return 1000.0f / ms;
}

/** Convert a note length + BPM to time in seconds. */
inline float noteLengthToSeconds(NoteLength nl, float bpm)
{
    return noteLengthToMs(nl, bpm) / 1000.0f;
}

/** Populate a ComboBox with all note length options. */
inline void populateNoteLengthBox(juce::ComboBox& box)
{
    box.clear();
    for (int i = 0; i < static_cast<int>(NoteLength::NumLengths); ++i)
        box.addItem(noteLengthToString(static_cast<NoteLength>(i)), i + 1);
    box.setSelectedId(5); // default = 1/4
}
