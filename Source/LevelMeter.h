#pragma once
#include <JuceHeader.h>

class LevelMeter : public juce::Component, private juce::Timer
{
public:
    LevelMeter()
    {
        startTimerHz(30); // Update 30 times per second
    }
    
    void setLevels(float leftLevel, float rightLevel)
    {
        const float l = juce::jlimit(0.0f, 1.0f, leftLevel);
        const float r = juce::jlimit(0.0f, 1.0f, rightLevel);
        // Only update target if new value is higher (instant attack, smooth decay)
        if (l > targetLeftLevel)  targetLeftLevel  = l;
        if (r > targetRightLevel) targetRightLevel = r;
    }
    
    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();

        // Background
        g.setColour(juce::Colour(0xff1a1612));
        g.fillRect(bounds);

        const float gap     = 2.0f;
        const float labelW  = 12.0f;
        const float barH    = (bounds.getHeight() - gap) * 0.5f;

        // Left row
        auto leftRow  = juce::Rectangle<float>(bounds.getX(), bounds.getY(), bounds.getWidth(), barH);
        // Right row
        auto rightRow = juce::Rectangle<float>(bounds.getX(), bounds.getY() + barH + gap, bounds.getWidth(), barH);

        // Tiny L / R labels
        g.setFont(juce::Font(juce::FontOptions(juce::jmin(10.0f, barH))));
        g.setColour(juce::Colour(0xffe0d8ce));
        g.drawText("L", leftRow.removeFromLeft(labelW),  juce::Justification::centred, false);
        g.drawText("R", rightRow.removeFromLeft(labelW), juce::Justification::centred, false);

        drawMeter(g, leftRow.toNearestInt(),  displayLeftLevel);
        drawMeter(g, rightRow.toNearestInt(), displayRightLevel);

        // dB scale tick marks (drawn over both rows)
        g.setColour(juce::Colours::grey.withAlpha(0.5f));
        for (float db : { -40.0f, -20.0f, -10.0f, -6.0f, -3.0f, 0.0f })
        {
            float norm = dbToLinear(db);
            float x = bounds.getX() + labelW + norm * (bounds.getWidth() - labelW);
            g.drawVerticalLine(static_cast<int>(x),
                               bounds.getY(),
                               bounds.getBottom());
        }
    }
    
private:
    void timerCallback() override
    {
        // Smooth display toward target
        displayLeftLevel  = displayLeftLevel  * 0.6f + targetLeftLevel  * 0.4f;
        displayRightLevel = displayRightLevel * 0.6f + targetRightLevel * 0.4f;

        // Slow decay of target (hold peaks longer)
        targetLeftLevel  *= 0.92f;
        targetRightLevel *= 0.92f;

        repaint();
    }
    
    void drawMeter(juce::Graphics& g, juce::Rectangle<int> bounds, float level)
    {
        auto meterBounds = bounds.reduced(0, 1);

        // Background track
        g.setColour(juce::Colour(0xff3a3228));
        g.fillRect(meterBounds);

        if (level <= 0.0f) return;

        // Active level bar
        int levelWidth = static_cast<int>(meterBounds.getWidth() * level);
        auto activeBounds = meterBounds.withWidth(juce::jmax(1, levelWidth));

        juce::ColourGradient gradient(
            juce::Colour(0xff80a070), (float)activeBounds.getX(), 0,
            juce::Colour(0xffb05050), (float)activeBounds.getRight(), 0,
            false
        );
        gradient.addColour(0.75, juce::Colour(0xffb0a060));
        g.setGradientFill(gradient);
        g.fillRect(activeBounds);

        // Clip indicator
        if (level >= 0.99f)
        {
            g.setColour(juce::Colours::red.brighter());
            g.fillRect(meterBounds.withWidth(3).withRightX(meterBounds.getRight()));
        }
    }
    
    float dbToLinear(float db)
    {
        return std::pow(10.0f, db / 20.0f);
    }
    
    float targetLeftLevel = 0.0f;
    float targetRightLevel = 0.0f;
    float displayLeftLevel = 0.0f;
    float displayRightLevel = 0.0f;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LevelMeter)
};
