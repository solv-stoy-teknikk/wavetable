#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    A self-contained panel for a single FM operator.
    Owns Level, Ratio, and Mod Index rotary sliders laid out horizontally.
    Draws a branded panel background with a coloured top bar
    keyed to the operator number (1-4).
    Slider names ("Level", "Ratio", "Mod") are rendered by SolvLookAndFeel.
*/
class OperatorPanel : public juce::Component
{
public:
    OperatorPanel(int operatorNumber)
        : opNumber(operatorNumber)
    {
        auto accentColour = getAccentColour(opNumber);

        // ── Title label ──
        titleLabel.setText("OP " + juce::String(opNumber), juce::dontSendNotification);
        titleLabel.setColour(juce::Label::textColourId, accentColour);
        titleLabel.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        titleLabel.setJustificationType(juce::Justification::centred);
        titleLabel.setFont(juce::Font(juce::FontOptions().withHeight(15.0f).withStyle("Bold")));
        addAndMakeVisible(titleLabel);

        // ── Level ──
        setupRotarySlider(levelSlider, accentColour);
        levelSlider.setRange(0.0, 1.0, 0.01);
        levelSlider.setValue(opNumber == 1 ? 1.0 : (opNumber == 2 ? 0.5 : 0.0));
        levelSlider.setName("Level");
        addAndMakeVisible(levelSlider);

        // ── Ratio ──
        setupRotarySlider(ratioSlider, accentColour.brighter(0.2f));
        ratioSlider.setRange(0.25, 16.0, 0.25);
        ratioSlider.setValue(1.0);
        ratioSlider.setName("Ratio");
        addAndMakeVisible(ratioSlider);

        // ── Mod Index ──
        setupRotarySlider(modIndexSlider, accentColour.brighter(0.4f));
        modIndexSlider.setRange(0.0, 10.0, 0.1);
        modIndexSlider.setValue(opNumber == 1 ? 2.0 : 0.0);
        modIndexSlider.setName("Mod");
        addAndMakeVisible(modIndexSlider);
    }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced(2.0f);

        // Panel background
        g.setColour(juce::Colour(0xff242428).withAlpha(0.7f));
        g.fillRoundedRectangle(bounds, 6.0f);

        // Thin border
        g.setColour(juce::Colour(0xff3c3c44));
        g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

        // Coloured top bar
        auto barHeight = 3.0f;
        g.setColour(getAccentColour(opNumber));
        g.fillRoundedRectangle(bounds.getX() + 4.0f, bounds.getY(),
                               bounds.getWidth() - 8.0f, barHeight, 1.5f);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(4);
        area.removeFromTop(4); // spacing below top accent bar

        // Title at top
        titleLabel.setBounds(area.removeFromTop(juce::jmax(14, area.getHeight() / 8)));

        // 3 knobs side by side — fixed 48px wide, centred in each cell
        int knobWidth = area.getWidth() / 3;
        int knobH = juce::jmin(area.getHeight(), 68);
        levelSlider.setBounds(area.removeFromLeft(knobWidth).withSizeKeepingCentre(48, knobH));
        ratioSlider.setBounds(area.removeFromLeft(knobWidth).withSizeKeepingCentre(48, knobH));
        modIndexSlider.setBounds(area.withSizeKeepingCentre(48, knobH));
    }

    // Accessors
    juce::Slider& getLevelSlider()    { return levelSlider; }
    juce::Slider& getRatioSlider()    { return ratioSlider; }
    juce::Slider& getModIndexSlider() { return modIndexSlider; }

private:
    int opNumber;

    juce::Label  titleLabel;
    juce::Slider levelSlider;
    juce::Slider ratioSlider;
    juce::Slider modIndexSlider;

    void setupRotarySlider(juce::Slider& slider, juce::Colour colour)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 44, 12);
        slider.setColour(juce::Slider::thumbColourId, colour);
        slider.setColour(juce::Slider::rotarySliderFillColourId, colour);
        slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff363644));
        slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffc8c8d2));
        slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff141418));
    }

    static juce::Colour getAccentColour(int op)
    {
        switch (op)
        {
            case 1:  return juce::Colour(0xff68b0a0); // muted teal
            case 2:  return juce::Colour(0xff8878b0); // muted lavender
            case 3:  return juce::Colour(0xffb07080); // dusty rose
            case 4:  return juce::Colour(0xffb0a060); // muted brass
            default: return juce::Colour(0xffc8c8d2);
        }
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OperatorPanel)
};
