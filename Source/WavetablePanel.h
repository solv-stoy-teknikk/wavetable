#pragma once

#include <JuceHeader.h>
#include "WavetableVoice.h"

//==============================================================================
/**
    Panel for one wavetable oscillator.
    Provides: Shape selector, Morph Target selector, Morph knob, Level knob,
    Ratio knob, and Detune knob. Styled to match the original OperatorPanel.
*/
class WavetablePanel : public juce::Component
{
public:
    WavetablePanel(int oscillatorNumber)
        : oscNumber(oscillatorNumber)
    {
        auto accentColour = getAccentColour(oscNumber);

        // ── Title label ──
        titleLabel.setText("OSC " + juce::String(oscNumber), juce::dontSendNotification);
        titleLabel.setColour(juce::Label::textColourId, accentColour);
        titleLabel.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        titleLabel.setJustificationType(juce::Justification::centred);
        titleLabel.setFont(juce::Font(juce::FontOptions().withHeight(15.0f).withStyle("Bold")));
        addAndMakeVisible(titleLabel);

        // ── Shape selector ──
        for (int i = 0; i < WavetableData::getNumShapes(); ++i)
            shapeBox.addItem(WavetableData::shapeToString(static_cast<WavetableData::Shape>(i)), i + 1);
        shapeBox.setSelectedId(oscNumber == 1 ? 3 : 4); // Osc1=Saw, Osc2=Square default
        addAndMakeVisible(shapeBox);

        // ── Morph Target selector ──
        for (int i = 0; i < WavetableData::getNumShapes(); ++i)
            morphTargetBox.addItem(WavetableData::shapeToString(static_cast<WavetableData::Shape>(i)), i + 1);
        morphTargetBox.setSelectedId(oscNumber == 1 ? 4 : 1); // Osc1→Square, Osc2→Sine
        addAndMakeVisible(morphTargetBox);

        // ── Morph knob ──
        setupRotarySlider(morphSlider, accentColour.brighter(0.2f));
        morphSlider.setRange(0.0, 1.0, 0.01);
        morphSlider.setValue(0.0);
        morphSlider.setName("Morph");
        addAndMakeVisible(morphSlider);

        // ── Level knob ──
        setupRotarySlider(levelSlider, accentColour);
        levelSlider.setRange(0.0, 1.0, 0.01);
        levelSlider.setValue(oscNumber == 1 ? 1.0 : 0.0);
        levelSlider.setName("Level");
        addAndMakeVisible(levelSlider);

        // ── Ratio knob ──
        setupRotarySlider(ratioSlider, accentColour.brighter(0.1f));
        ratioSlider.setRange(0.25, 16.0, 0.25);
        ratioSlider.setValue(1.0);
        ratioSlider.setName("Ratio");
        addAndMakeVisible(ratioSlider);

        // ── Detune knob ──
        setupRotarySlider(detuneSlider, accentColour.brighter(0.3f));
        detuneSlider.setRange(-100.0, 100.0, 0.1);
        detuneSlider.setValue(0.0);
        detuneSlider.setName("Detune");
        detuneSlider.setTextValueSuffix(" ct");
        addAndMakeVisible(detuneSlider);
    }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced(2.0f);

        // Panel background
        g.setColour(juce::Colour(0xff332d27).withAlpha(0.7f));
        g.fillRoundedRectangle(bounds, 6.0f);

        // Thin border
        g.setColour(juce::Colour(0xff524a40));
        g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

        // Coloured top bar
        auto barHeight = 3.0f;
        g.setColour(getAccentColour(oscNumber));
        g.fillRoundedRectangle(bounds.getX() + 4.0f, bounds.getY(),
                               bounds.getWidth() - 8.0f, barHeight, 1.5f);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(4);
        area.removeFromTop(4); // spacing below top accent bar

        // Title at top
        titleLabel.setBounds(area.removeFromTop(juce::jmax(14, area.getHeight() / 10)));

        // Shape selectors row
        auto selectorRow = area.removeFromTop(juce::jmax(20, area.getHeight() / 6));
        int halfSel = selectorRow.getWidth() / 2;
        shapeBox.setBounds(selectorRow.removeFromLeft(halfSel).reduced(2, 1));
        morphTargetBox.setBounds(selectorRow.reduced(2, 1));

        // 4 knobs in a 2x2 grid
        int knobW = area.getWidth() / 2;
        int knobH = juce::jmin(area.getHeight() / 2, 68);

        auto topRow = area.removeFromTop(knobH);
        morphSlider.setBounds(topRow.removeFromLeft(knobW).withSizeKeepingCentre(48, knobH));
        levelSlider.setBounds(topRow.withSizeKeepingCentre(48, knobH));

        auto bottomRow = area.removeFromTop(knobH);
        ratioSlider.setBounds(bottomRow.removeFromLeft(knobW).withSizeKeepingCentre(48, knobH));
        detuneSlider.setBounds(bottomRow.withSizeKeepingCentre(48, knobH));
    }

    // Accessors
    juce::ComboBox& getShapeBox()           { return shapeBox; }
    juce::ComboBox& getMorphTargetBox()      { return morphTargetBox; }
    juce::Slider&   getMorphSlider()         { return morphSlider; }
    juce::Slider&   getLevelSlider()         { return levelSlider; }
    juce::Slider&   getRatioSlider()         { return ratioSlider; }
    juce::Slider&   getDetuneSlider()        { return detuneSlider; }

private:
    int oscNumber;

    juce::Label    titleLabel;
    juce::ComboBox shapeBox;
    juce::ComboBox morphTargetBox;
    juce::Slider   morphSlider;
    juce::Slider   levelSlider;
    juce::Slider   ratioSlider;
    juce::Slider   detuneSlider;

    void setupRotarySlider(juce::Slider& slider, juce::Colour colour)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 44, 12);
        slider.setColour(juce::Slider::thumbColourId, colour);
        slider.setColour(juce::Slider::rotarySliderFillColourId, colour);
        slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colours::darkgrey);
        slider.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
        slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1e1a16));
    }

    static juce::Colour getAccentColour(int osc)
    {
        switch (osc)
        {
            case 1:  return juce::Colour(0xff68b0a0); // muted teal (same as Op1)
            case 2:  return juce::Colour(0xff8878b0); // muted lavender (same as Op2)
            default: return juce::Colour(0xffe0d8ce);
        }
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WavetablePanel)
};

//==============================================================================
/**
    Unison panel for controlling shared unison parameters.
*/
class UnisonPanel : public juce::Component
{
public:
    UnisonPanel()
    {
        auto accentColour = juce::Colour(0xffb0a060); // brass accent

        // ── Title ──
        titleLabel.setText("UNISON", juce::dontSendNotification);
        titleLabel.setColour(juce::Label::textColourId, accentColour);
        titleLabel.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        titleLabel.setJustificationType(juce::Justification::centred);
        titleLabel.setFont(juce::Font(juce::FontOptions().withHeight(15.0f).withStyle("Bold")));
        addAndMakeVisible(titleLabel);

        // ── Voices slider ──
        setupRotarySlider(voicesSlider, accentColour);
        voicesSlider.setRange(1.0, 7.0, 1.0);
        voicesSlider.setValue(1.0);
        voicesSlider.setName("Voices");
        addAndMakeVisible(voicesSlider);

        // ── Spread slider ──
        setupRotarySlider(spreadSlider, accentColour.brighter(0.2f));
        spreadSlider.setRange(0.0, 100.0, 0.1);
        spreadSlider.setValue(20.0);
        spreadSlider.setName("Spread");
        spreadSlider.setTextValueSuffix(" ct");
        addAndMakeVisible(spreadSlider);
    }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced(2.0f);
        g.setColour(juce::Colour(0xff332d27).withAlpha(0.7f));
        g.fillRoundedRectangle(bounds, 6.0f);
        g.setColour(juce::Colour(0xff524a40));
        g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

        auto barHeight = 3.0f;
        g.setColour(juce::Colour(0xffb0a060));
        g.fillRoundedRectangle(bounds.getX() + 4.0f, bounds.getY(),
                               bounds.getWidth() - 8.0f, barHeight, 1.5f);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(4);
        area.removeFromTop(4);
        titleLabel.setBounds(area.removeFromTop(juce::jmax(14, area.getHeight() / 8)));

        int knobW = area.getWidth() / 2;
        int knobH = juce::jmin(area.getHeight(), 68);
        voicesSlider.setBounds(area.removeFromLeft(knobW).withSizeKeepingCentre(48, knobH));
        spreadSlider.setBounds(area.withSizeKeepingCentre(48, knobH));
    }

    juce::Slider& getVoicesSlider() { return voicesSlider; }
    juce::Slider& getSpreadSlider() { return spreadSlider; }

private:
    juce::Label  titleLabel;
    juce::Slider voicesSlider;
    juce::Slider spreadSlider;

    void setupRotarySlider(juce::Slider& slider, juce::Colour colour)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 44, 12);
        slider.setColour(juce::Slider::thumbColourId, colour);
        slider.setColour(juce::Slider::rotarySliderFillColourId, colour);
        slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colours::darkgrey);
        slider.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
        slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1e1a16));
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UnisonPanel)
};
