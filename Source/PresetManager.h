#pragma once

#include <JuceHeader.h>

//==============================================================================
/** Built-in factory presets stored as parameter key-value maps.
 *
 *  Shape IDs (1-indexed, matching WavetableData::Shape):
 *   1=Sine  2=Triangle  3=Saw  4=Square  5=Pulse25
 *   6=SuperSaw  7=Organ  8=Digital  9=Warm  10=Harsh
 *
 *  LFO target IDs (1-indexed, matching LFOTarget enum):
 *   1=None  2=OscAMorph  3=OscALevel … 8=FilterCutoff  9=FilterRes …
 */
class BuiltInPresets
{
public:
    static juce::StringArray getNames()
    {
        return { "Initialize", "Warm Pad", "Pluck Lead", "Super Saw",
                 "Pipe Organ", "Digital Glass", "Bass Sub",
                 "Aether", "Harsh Lead", "Pulse Chord" };
    }

    /** Return the preset with the given 0-based index, or an empty array. */
    static juce::StringPairArray get(int index)
    {
        switch (index)
        {
            case 0:  return initialize();
            case 1:  return warmPad();
            case 2:  return pluckLead();
            case 3:  return superSaw();
            case 4:  return pipeOrgan();
            case 5:  return digitalGlass();
            case 6:  return bassSub();
            case 7:  return aether();
            case 8:  return harshLead();
            case 9:  return pulseChord();
            default: return {};
        }
    }

private:
    // ---- builder -------------------------------------------------------
    struct PB
    {
        juce::StringPairArray p;

        PB& osc(int n, int shape, int morphTgt, float morph,
                float level, float ratio, float detune)
        {
            juce::String pre = "osc" + juce::String(n) + "_";
            p.set(pre + "shape",       juce::String(shape));
            p.set(pre + "morphTarget", juce::String(morphTgt));
            p.set(pre + "morph",       juce::String(morph,  4));
            p.set(pre + "level",       juce::String(level,  4));
            p.set(pre + "ratio",       juce::String(ratio,  4));
            p.set(pre + "detune",      juce::String(detune, 4));
            return *this;
        }

        PB& uni(int voices, float spread)
        {
            p.set("unisonVoices", juce::String(voices));
            p.set("unisonSpread", juce::String(spread, 2));
            return *this;
        }

        PB& env(float a, float d, float s, float r)
        {
            p.set("attack",  juce::String(a, 4));
            p.set("decay",   juce::String(d, 4));
            p.set("sustain", juce::String(s, 4));
            p.set("release", juce::String(r, 4));
            return *this;
        }

        PB& flt(float cutoff, float res, int on)
        {
            p.set("filterCutoff", juce::String(cutoff, 2));
            p.set("filterRes",    juce::String(res,    3));
            p.set("filterEnable", juce::String(on));
            return *this;
        }

        PB& dly(float time, float fb, float mix,
                float modDepth, float modRate, int on)
        {
            p.set("delayTime",     juce::String(time,     2));
            p.set("delayFeedback", juce::String(fb,       3));
            p.set("delayMix",      juce::String(mix,      3));
            p.set("delayModDepth", juce::String(modDepth, 4));
            p.set("delayModRate",  juce::String(modRate,  3));
            p.set("delayEnable",   juce::String(on));
            return *this;
        }

        PB& rev(float mix, int on, float room,
                float damp, float early, float decay)
        {
            p.set("reverbMix",       juce::String(mix,   3));
            p.set("reverbEnable",    juce::String(on));
            p.set("reverbRoomSize",  juce::String(room,  3));
            p.set("reverbDamping",   juce::String(damp,  3));
            p.set("reverbEarlyRefl", juce::String(early, 3));
            p.set("reverbDecayTime", juce::String(decay, 3));
            return *this;
        }

        /** lfoShape: 1=Sine 2=Tri 3=Saw 4=Sq
         *  lfoTarget: 1=None 2=OscAMorph … 8=FilterCutoff … */
        PB& lfo(int shape, int target, float rate,
                float depth, int on, int sync = 0, int noteLen = 5)
        {
            p.set("lfoShape",   juce::String(shape));
            p.set("lfoTarget",  juce::String(target));
            p.set("lfoRate",    juce::String(rate,  3));
            p.set("lfoDepth",   juce::String(depth, 3));
            p.set("lfoEnable",  juce::String(on));
            p.set("lfoSync",    juce::String(sync));
            p.set("lfoNoteLen", juce::String(noteLen));
            return *this;
        }

        PB& bpm(float b) { p.set("bpm", juce::String(b, 1)); return *this; }

        juce::StringPairArray build() { return p; }
    };

    // ---- presets -------------------------------------------------------

    static juce::StringPairArray initialize()
    {
        return PB()
            .osc(1, 1,1, 0.0f, 0.7f, 1.0f, 0.0f)
            .osc(2, 1,1, 0.0f, 0.5f, 1.0f, 0.0f)
            .uni(1, 20.0f)
            .env(0.01f,  0.10f, 0.70f, 0.50f)
            .flt(5000.0f, 1.0f, 1)
            .dly(250.0f, 0.50f, 0.30f, 0.020f, 0.5f, 0)
            .rev(0.30f, 0, 0.5f, 0.5f, 0.5f, 1.5f)
            .lfo(1, 1, 1.0f, 0.5f, 0)
            .bpm(120.0f)
            .build();
    }

    static juce::StringPairArray warmPad()
    {
        // Warm + Sine, unison 4, slow attack, lush reverb
        return PB()
            .osc(1, 9,1, 0.3f, 0.8f, 1.0f, 0.0f)
            .osc(2, 1,9, 0.2f, 0.5f, 2.0f, 7.0f)
            .uni(4, 30.0f)
            .env(0.40f, 0.30f, 0.80f, 1.20f)
            .flt(3500.0f, 2.0f, 1)
            .dly(375.0f, 0.40f, 0.20f, 0.010f, 0.3f, 0)
            .rev(0.50f, 1, 0.7f, 0.4f, 0.6f, 2.5f)
            .lfo(1, 1, 0.3f, 0.3f, 0)
            .bpm(120.0f)
            .build();
    }

    static juce::StringPairArray pluckLead()
    {
        // Saw morph to Triangle, tight pluck envelope, no effects
        return PB()
            .osc(1, 3,2, 0.0f, 0.9f, 1.0f, 0.0f)
            .osc(2, 2,1, 0.5f, 0.2f, 2.0f, 0.0f)
            .uni(1, 20.0f)
            .env(0.002f, 0.12f, 0.0f, 0.25f)
            .flt(3500.0f, 3.0f, 1)
            .dly(250.0f, 0.50f, 0.00f, 0.020f, 0.5f, 0)
            .rev(0.00f, 0, 0.5f, 0.5f, 0.5f, 1.5f)
            .lfo(1, 1, 1.0f, 0.0f, 0)
            .bpm(120.0f)
            .build();
    }

    static juce::StringPairArray superSaw()
    {
        // Dual SuperSaw, unison 4, slight chorus delay
        return PB()
            .osc(1, 6,3, 0.0f, 0.85f, 1.0f,  0.0f)
            .osc(2, 6,6, 0.5f, 0.60f, 1.0f, 12.0f)
            .uni(4, 25.0f)
            .env(0.05f, 0.20f, 0.80f, 0.60f)
            .flt(6000.0f, 1.5f, 1)
            .dly(300.0f, 0.45f, 0.30f, 0.020f, 0.5f, 1)
            .rev(0.20f, 0, 0.5f, 0.5f, 0.5f, 1.5f)
            .lfo(1, 1, 1.0f, 0.5f, 0)
            .bpm(120.0f)
            .build();
    }

    static juce::StringPairArray pipeOrgan()
    {
        // Organ + upper octave Sine, fast attack/release, cathedral reverb
        return PB()
            .osc(1, 7,7, 0.0f, 0.9f, 1.0f, 0.0f)
            .osc(2, 1,7, 0.3f, 0.4f, 2.0f, 0.0f)
            .uni(1, 20.0f)
            .env(0.01f, 0.05f, 0.95f, 0.08f)
            .flt(6000.0f, 1.0f, 1)
            .dly(250.0f, 0.50f, 0.00f, 0.020f, 0.5f, 0)
            .rev(0.35f, 1, 0.6f, 0.3f, 0.7f, 1.8f)
            .lfo(1, 1, 1.0f, 0.5f, 0)
            .bpm(120.0f)
            .build();
    }

    static juce::StringPairArray digitalGlass()
    {
        // Digital morphing to Warm, LFO sweeping filter cutoff
        return PB()
            .osc(1, 8,9, 0.5f, 0.75f, 1.0f, 0.0f)
            .osc(2, 1,8, 0.0f, 0.30f, 4.0f, 0.0f)
            .uni(2, 15.0f)
            .env(0.005f, 0.30f, 0.50f, 0.80f)
            .flt(4500.0f, 4.0f, 1)
            .dly(250.0f, 0.50f, 0.00f, 0.020f, 0.5f, 0)
            .rev(0.40f, 1, 0.5f, 0.6f, 0.4f, 1.2f)
            .lfo(1, 8, 0.5f, 0.40f, 1)   // target 8 = FilterCutoff
            .bpm(120.0f)
            .build();
    }

    static juce::StringPairArray bassSub()
    {
        // Sine at sub-octave (ratio 0.5) + Saw, deep lowpass, tight envelope
        return PB()
            .osc(1, 1,1, 0.0f, 0.9f, 0.5f, 0.0f)
            .osc(2, 3,4, 0.3f, 0.5f, 1.0f, 0.0f)
            .uni(1, 20.0f)
            .env(0.005f, 0.15f, 0.60f, 0.20f)
            .flt(1200.0f, 3.0f, 1)
            .dly(250.0f, 0.50f, 0.00f, 0.020f, 0.5f, 0)
            .rev(0.00f, 0, 0.5f, 0.5f, 0.5f, 1.5f)
            .lfo(1, 1, 1.0f, 0.5f, 0)
            .bpm(120.0f)
            .build();
    }

    static juce::StringPairArray aether()
    {
        // Warm+Organ, very slow ADSR, huge reverb, delay, LFO on Osc A morph
        return PB()
            .osc(1, 9,7, 0.4f, 0.8f, 1.0f, 0.0f)
            .osc(2, 7,9, 0.3f, 0.6f, 1.0f, 5.0f)
            .uni(3, 20.0f)
            .env(0.60f, 0.50f, 0.85f, 1.80f)
            .flt(5500.0f, 1.5f, 1)
            .dly(400.0f, 0.50f, 0.30f, 0.020f, 0.4f, 1)
            .rev(0.55f, 1, 0.8f, 0.5f, 0.65f, 3.0f)
            .lfo(1, 2, 0.15f, 0.5f, 1)   // target 2 = OscAMorph
            .bpm(120.0f)
            .build();
    }

    static juce::StringPairArray harshLead()
    {
        // Harsh + Square, punchy envelope, filter resonance, delay
        return PB()
            .osc(1, 10,4, 0.2f, 0.9f, 1.0f, 0.0f)
            .osc(2,  4,10, 0.5f, 0.4f, 1.0f, 0.0f)
            .uni(1, 20.0f)
            .env(0.003f, 0.08f, 0.70f, 0.15f)
            .flt(4000.0f, 5.0f, 1)
            .dly(220.0f, 0.35f, 0.25f, 0.030f, 0.7f, 1)
            .rev(0.10f, 0, 0.5f, 0.5f, 0.5f, 1.5f)
            .lfo(1, 1, 1.0f, 0.5f, 0)
            .bpm(120.0f)
            .build();
    }

    static juce::StringPairArray pulseChord()
    {
        // Pulse25 + SuperSaw, unison 3, moderate reverb
        return PB()
            .osc(1, 5,6, 0.0f, 0.8f, 1.0f, 0.0f)
            .osc(2, 6,5, 0.3f, 0.5f, 1.0f, 7.0f)
            .uni(3, 22.0f)
            .env(0.03f, 0.20f, 0.75f, 0.80f)
            .flt(5000.0f, 2.0f, 1)
            .dly(375.0f, 0.40f, 0.20f, 0.020f, 0.5f, 0)
            .rev(0.40f, 1, 0.65f, 0.45f, 0.60f, 2.0f)
            .lfo(1, 1, 1.0f, 0.5f, 0)
            .bpm(120.0f)
            .build();
    }
};

//==============================================================================
/** Simple preset manager that saves/loads parameter state as XML files. */
class PresetManager
{
public:
    /** Save a set of parameter key-value pairs to an XML file. */
    static bool savePreset(const juce::File& file, const juce::StringPairArray& params)
    {
        juce::XmlElement root("SolvPreset");
        root.setAttribute("version", "1.0");

        for (const auto& key : params.getAllKeys())
            root.setAttribute(key, params[key]);

        return root.writeTo(file);
    }

    /** Load parameter key-value pairs from an XML preset file. */
    static juce::StringPairArray loadPreset(const juce::File& file)
    {
        juce::StringPairArray params;

        auto xml = juce::XmlDocument::parse(file);
        if (xml != nullptr && xml->getTagName() == "SolvPreset")
        {
            for (int i = 0; i < xml->getNumAttributes(); ++i)
                params.set(xml->getAttributeName(i), xml->getAttributeValue(i));
        }

        return params;
    }

    /** Return (and create if needed) the default preset directory. */
    static juce::File getPresetsDirectory()
    {
        auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                       .getChildFile("Solv")
                       .getChildFile("Presets");
        dir.createDirectory();
        return dir;
    }
};
