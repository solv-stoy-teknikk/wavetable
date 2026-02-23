#pragma once
#include <JuceHeader.h>

class ADSRDisplay : public juce::Component
{
public:
    ADSRDisplay()
    {
        setInterceptsMouseClicks(false, false);
    }
    
    void setADSRParameters(float attack, float decay, float sustain, float release)
    {
        attackTime = attack;
        decayTime = decay;
        sustainLevel = sustain;
        releaseTime = release;
        repaint();
    }
    
    void paint(juce::Graphics& g) override
    {
        auto outer = getLocalBounds().toFloat();

        // Draw background
        g.fillAll(juce::Colour(0xff141418));
        g.setColour(juce::Colour(0xff1c1c22));
        g.fillRect(outer);

        // Graph area with enough inset so lines never kiss the border
        auto bounds = outer.reduced(10.0f, 10.0f);

        
        // Draw grid
        g.setColour(juce::Colour(0x50b89060));
        for (int i = 1; i < 4; ++i)
        {
            float y = bounds.getY() + bounds.getHeight() * i / 4;
            g.drawLine(bounds.getX(), y, bounds.getRight(), y, 1.0f);
        }
        
        // Calculate envelope shape
        float totalTime = attackTime + decayTime + releaseTime;
        if (totalTime <= 0.0f) totalTime = 1.0f;
        
        juce::Path envelopePath;
        
        // Start at bottom left
        envelopePath.startNewSubPath(bounds.getX(), bounds.getBottom());
        
        // Attack phase
        float attackWidth = (attackTime / totalTime) * bounds.getWidth();
        envelopePath.lineTo(bounds.getX() + attackWidth, bounds.getY());
        
        // Decay phase
        float decayWidth = (decayTime / totalTime) * bounds.getWidth();
        float sustainY = bounds.getY() + (1.0f - sustainLevel) * bounds.getHeight();
        envelopePath.lineTo(bounds.getX() + attackWidth + decayWidth, sustainY);
        
        // Sustain phase (horizontal line)
        float sustainWidth = bounds.getWidth() * 0.2f; // 20% of width for sustain
        envelopePath.lineTo(bounds.getX() + attackWidth + decayWidth + sustainWidth, sustainY);
        
        // Release phase
        float releaseWidth = (releaseTime / totalTime) * bounds.getWidth();
        envelopePath.lineTo(bounds.getX() + attackWidth + decayWidth + sustainWidth + releaseWidth, 
                           bounds.getBottom());
        
        // Draw the envelope
        g.setColour(juce::Colour(0xffb89060).withAlpha(0.4f));
        g.strokePath(envelopePath, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved));
        
        // Draw labels
        g.setColour(juce::Colour(0xffb89060));
        g.setFont(juce::FontOptions(11.0f));
        g.drawText("A", bounds.getX(), bounds.getBottom() - 15, 30, 15, juce::Justification::left);
        g.drawText("D", bounds.getX() + attackWidth, bounds.getBottom() - 15, 30, 15, juce::Justification::left);
        g.drawText("S", bounds.getX() + attackWidth + decayWidth, bounds.getBottom() - 15, 30, 15, juce::Justification::left);
        g.drawText("R", bounds.getRight() - 30, bounds.getBottom() - 15, 30, 15, juce::Justification::right);
    }
    
private:
    float attackTime = 0.9f;
    float decayTime = 0.9f;
    float sustainLevel = 0.8f;
    float releaseTime = 3.5f;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ADSRDisplay)
};
