#pragma once

#include <JuceHeader.h>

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
