#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    Custom LookAndFeel for the Sølv synthesizer.
    Provides branded rotary knobs, linear sliders, toggle buttons,
    combo boxes, and text buttons, plus the embedded Chakra Petch typeface.
*/
class SolvLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SolvLookAndFeel();
    ~SolvLookAndFeel() override = default;

    //==============================================================================
    // Typeface / Font overrides
    juce::Typeface::Ptr getTypefaceForFont(const juce::Font& font) override;

    //==============================================================================
    // Drawing overrides
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override;

    void drawLinearSlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle, juce::Slider&) override;

    void drawToggleButton(juce::Graphics&, juce::ToggleButton&,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;

    void drawButtonBackground(juce::Graphics&, juce::Button&,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics&, int width, int height,
                      bool isButtonDown, int buttonX, int buttonY,
                      int buttonW, int buttonH, juce::ComboBox&) override;

    void drawLabel(juce::Graphics&, juce::Label&) override;

    //==============================================================================
    // Font helpers used in components
    juce::Font getLabelFont(juce::Label&) override;
    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;

private:
    juce::Typeface::Ptr typefaceRegular;
    juce::Typeface::Ptr typefaceBold;

    // Cached knob SVG drawable
    std::unique_ptr<juce::Drawable> knobBase;

    // Power button images (used when button name == "power")
    juce::Image powerButtonOff;
    juce::Image powerButtonOn;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SolvLookAndFeel)
};
