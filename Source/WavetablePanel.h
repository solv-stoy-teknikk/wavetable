#pragma once

#include <JuceHeader.h>
#include "WavetableVoice.h"

//==============================================================================
/**
    Analog oscilloscope-style waveform display.
    Renders the current (possibly morphed) wavetable with phosphor-green glow.
*/
class WaveDisplay : public juce::Component
{
public:
    WaveDisplay()
    {
        setInterceptsMouseClicks(false, false);
        WavetableData::initialise();
    }

    void setShapeA(WavetableData::Shape s) { if (shapeA != s) { shapeA = s; repaint(); } }
    void setShapeB(WavetableData::Shape s) { if (shapeB != s) { shapeB = s; repaint(); } }
    void setMorph (float m)
    {
        float clamped = juce::jlimit(0.0f, 1.0f, m);
        if (std::abs(clamped - morph) > 0.005f) { morph = clamped; repaint(); }
    }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        const float w = bounds.getWidth();
        const float h = bounds.getHeight();
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();

        // ── CRT body / screen ──
        const float bezel = 2.0f;
        auto screenRect = bounds.reduced(bezel);

        // Dark screen background with a slight green tint
        g.setColour(juce::Colour(0xff0b100c));
        g.fillRoundedRectangle(screenRect, 4.0f);

        // Subtle scanlines (every 3 px)
        g.setColour(juce::Colour(0x10000000));
        for (float y = screenRect.getY(); y < screenRect.getBottom(); y += 3.0f)
            g.fillRect(screenRect.getX(), y, screenRect.getWidth(), 1.0f);

        // Subtle radial vignette (paint dark edges)
        {
            juce::ColourGradient vig(juce::Colours::transparentBlack, cx, cy,
                                     juce::Colour(0x60000000), bounds.getX(), bounds.getY(), true);
            g.setGradientFill(vig);
            g.fillRoundedRectangle(screenRect, 4.0f);
        }

        // Thin bezel ring
        g.setColour(juce::Colour(0xff3a3a38));
        g.drawRoundedRectangle(bounds.reduced(1.0f), 4.0f, 1.5f);

        // ── Sample the (possibly morphed) wavetable ──
        const auto& tableA = WavetableData::getTable(shapeA);
        const auto& tableB = WavetableData::getTable(shapeB);
        const int   tsz    = WavetableData::getTableSize();
        const int   numPts = juce::jmin(static_cast<int>(w), 256);
        if (numPts < 2) return;

        // Build waveform path – sample one full cycle
        auto makeWavePath = [&](float thickness) -> juce::Path
        {
            juce::Path p;
            const float margin = bezel + 3.0f;
            const float drawW  = w - margin * 2.0f;
            const float drawH  = h - margin * 2.0f;
            const float midY   = margin + drawH * 0.5f;

            for (int pt = 0; pt < numPts; ++pt)
            {
                float tNorm   = static_cast<float>(pt) / static_cast<float>(numPts - 1);
                float tableIdx = tNorm * static_cast<float>(tsz - 1);
                int   idx0    = static_cast<int>(tableIdx) % tsz;
                int   idx1    = (idx0 + 1) % tsz;
                float frac    = tableIdx - std::floor(tableIdx);

                float sA = tableA[static_cast<size_t>(idx0)] * (1.0f - frac)
                         + tableA[static_cast<size_t>(idx1)] * frac;
                float sB = tableB[static_cast<size_t>(idx0)] * (1.0f - frac)
                         + tableB[static_cast<size_t>(idx1)] * frac;
                float s  = sA * (1.0f - morph) + sB * morph;

                float px = margin + tNorm * drawW;
                float py = midY - s * drawH * 0.45f; // 45% of half-height headroom

                if (pt == 0) p.startNewSubPath(px, py);
                else         p.lineTo(px, py);
            }
            return p;
        };

        // Glow pass (wide, dim, blurred illusion via multiple alpha strokes)
        const juce::Colour phosphorGlow(0x28a8ff60);
        const juce::Colour phosphorMid (0x60c8ff80);
        const juce::Colour phosphorBeam(0xffe0ffb0);

        g.saveState();
        g.reduceClipRegion(screenRect.toNearestIntEdges());

        auto glowPath = makeWavePath(6.0f);
        g.setColour(phosphorGlow);
        g.strokePath(glowPath, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
        g.setColour(phosphorMid);
        g.strokePath(glowPath, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));

        // Bright beam
        g.setColour(phosphorBeam);
        g.strokePath(glowPath, juce::PathStrokeType(1.0f, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));

        g.restoreState();
    }

private:
    WavetableData::Shape shapeA = WavetableData::Shape::Saw;
    WavetableData::Shape shapeB = WavetableData::Shape::Square;
    float morph = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveDisplay)
};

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
        setupMiniLabel(shapeLabel,     "WAVE",   accentColour);
        setupMiniLabel(morphToLabel,   "\xe2\x86\x92 MORPH", accentColour.withAlpha(0.65f));
        for (int i = 0; i < WavetableData::getNumShapes(); ++i)
            shapeBox.addItem(WavetableData::shapeToString(static_cast<WavetableData::Shape>(i)), i + 1);
        shapeBox.setSelectedId(oscNumber == 1 ? 3 : 4); // Osc1=Saw, Osc2=Square default
        addAndMakeVisible(shapeLabel);
        addAndMakeVisible(shapeBox);

        // ── Morph Target selector ──
        for (int i = 0; i < WavetableData::getNumShapes(); ++i)
            morphTargetBox.addItem(WavetableData::shapeToString(static_cast<WavetableData::Shape>(i)), i + 1);
        morphTargetBox.setSelectedId(oscNumber == 1 ? 4 : 1); // Osc1→Square, Osc2→Sine
        addAndMakeVisible(morphToLabel);
        addAndMakeVisible(morphTargetBox);

        // ── Wire waveDisplay to selectors / morph ──
        shapeBox.onChange = [this]
        {
            int id = shapeBox.getSelectedId() - 1;
            if (id >= 0) waveDisplay.setShapeA(static_cast<WavetableData::Shape>(id));
        };
        morphTargetBox.onChange = [this]
        {
            int id = morphTargetBox.getSelectedId() - 1;
            if (id >= 0) waveDisplay.setShapeB(static_cast<WavetableData::Shape>(id));
        };
        // Seed initial shapes from default selections
        waveDisplay.setShapeA(static_cast<WavetableData::Shape>(shapeBox.getSelectedId() - 1));
        waveDisplay.setShapeB(static_cast<WavetableData::Shape>(morphTargetBox.getSelectedId() - 1));
        addAndMakeVisible(waveDisplay);

        // ── Morph knob ──
        setupRotarySlider(morphSlider, accentColour.brighter(0.2f));
        morphSlider.setRange(0.0, 1.0, 0.01);
        morphSlider.setValue(0.0);
        morphSlider.setName("Morph");
        morphSlider.onValueChange = [this] { waveDisplay.setMorph(static_cast<float>(morphSlider.getValue())); };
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
        g.setColour(juce::Colour(0xff242428).withAlpha(0.7f));
        g.fillRoundedRectangle(bounds, 6.0f);

        // Thin border
        g.setColour(juce::Colour(0xff3c3c44));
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

        // Waveform display (phosphor oscilloscope)
        int dispH = juce::jmax(30, juce::jmin(50, area.getHeight() / 4));
        waveDisplay.setBounds(area.removeFromTop(dispH).reduced(2, 1));

        // Shape selector label row
        int labelH = juce::jmax(11, juce::jmin(14, area.getHeight() / 8));
        auto labelRow = area.removeFromTop(labelH);
        int halfLabel = labelRow.getWidth() / 2;
        shapeLabel.setBounds(labelRow.removeFromLeft(halfLabel).reduced(2, 0));
        morphToLabel.setBounds(labelRow.reduced(2, 0));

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

    WaveDisplay    waveDisplay;
    juce::Label    titleLabel;
    juce::Label    shapeLabel;
    juce::Label    morphToLabel;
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
        slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff363644));
        slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffc8c8d2));
        slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff141418));
    }

    void setupMiniLabel(juce::Label& lbl, const juce::String& text, juce::Colour colour)
    {
        lbl.setText(text, juce::dontSendNotification);
        lbl.setFont(juce::Font(juce::FontOptions().withHeight(10.5f).withStyle("Bold")));
        lbl.setColour(juce::Label::textColourId, colour);
        lbl.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        lbl.setJustificationType(juce::Justification::centredLeft);
        lbl.setInterceptsMouseClicks(false, false);
    }

    static juce::Colour getAccentColour(int osc)
    {
        switch (osc)
        {
            case 1:  return juce::Colour(0xff68b0a0); // muted teal (same as Op1)
            case 2:  return juce::Colour(0xff8878b0); // muted lavender (same as Op2)
            default: return juce::Colour(0xffc8c8d2);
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
        g.setColour(juce::Colour(0xff242428).withAlpha(0.7f));
        g.fillRoundedRectangle(bounds, 6.0f);
        g.setColour(juce::Colour(0xff3c3c44));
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
        slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff363644));
        slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffc8c8d2));
        slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff141418));
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UnisonPanel)
};
