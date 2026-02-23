#include "SolvLookAndFeel.h"
#include <BinaryData.h>

//==============================================================================
SolvLookAndFeel::SolvLookAndFeel()
{
    // Load embedded typefaces
    typefaceRegular = juce::Typeface::createSystemTypefaceFor(
        BinaryData::ChakraPetchRegular_ttf,
        BinaryData::ChakraPetchRegular_ttfSize);

    typefaceBold = juce::Typeface::createSystemTypefaceFor(
        BinaryData::ChakraPetchBold_ttf,
        BinaryData::ChakraPetchBold_ttfSize);

    // Load knob base SVG
    auto knobSvgXml = juce::XmlDocument::parse(
        juce::String(BinaryData::knob_base_svg, static_cast<size_t>(BinaryData::knob_base_svgSize)));
    if (knobSvgXml != nullptr)
        knobBase = juce::Drawable::createFromSVG(*knobSvgXml);

    // Load power button images
    powerButtonOff = juce::ImageCache::getFromMemory(BinaryData::button_power_off_png,
                                                      BinaryData::button_power_off_pngSize);
    powerButtonOn  = juce::ImageCache::getFromMemory(BinaryData::button_power_on_png,
                                                      BinaryData::button_power_on_pngSize);

    // ── Colour scheme (vintage hardware) ─────────────────────────
    auto creamText = juce::Colour(0xffe0d8ce);

    setColour(juce::ResizableWindow::backgroundColourId, juce::Colour(0xff28231e));
    setColour(juce::Label::textColourId, creamText);

    // Slider text box
    setColour(juce::Slider::textBoxTextColourId, creamText);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1e1a16));
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff4a4238));

    // Combo box
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff201c18));
    setColour(juce::ComboBox::textColourId, creamText);
    setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff504840));
    setColour(juce::ComboBox::arrowColourId, creamText);

    // PopupMenu
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff2a2520));
    setColour(juce::PopupMenu::textColourId, creamText);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff484038));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);

    // TextButton
    setColour(juce::TextButton::buttonColourId, juce::Colour(0xff3a3228));
    setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff504538));
    setColour(juce::TextButton::textColourOffId, creamText);
    setColour(juce::TextButton::textColourOnId, creamText);
}

//==============================================================================
juce::Typeface::Ptr SolvLookAndFeel::getTypefaceForFont(const juce::Font& font)
{
    if (font.isBold() || font.getTypefaceStyle() == "Bold")
        return typefaceBold;
    return typefaceRegular;
}

//==============================================================================
juce::Font SolvLookAndFeel::getLabelFont(juce::Label& label)
{
    auto height = juce::jmin(label.getFont().getHeight(), static_cast<float>(label.getHeight()));
    return juce::Font(juce::FontOptions(typefaceRegular).withHeight(juce::jmax(height, 11.0f)));
}

juce::Font SolvLookAndFeel::getTextButtonFont(juce::TextButton&, int buttonHeight)
{
    return juce::Font(juce::FontOptions(typefaceBold).withHeight(juce::jmin(16.0f, static_cast<float>(buttonHeight) * 0.7f)));
}

juce::Font SolvLookAndFeel::getComboBoxFont(juce::ComboBox&)
{
    return juce::Font(juce::FontOptions(typefaceRegular).withHeight(14.0f));
}

juce::Font SolvLookAndFeel::getPopupMenuFont()
{
    return juce::Font(juce::FontOptions(typefaceRegular).withHeight(14.0f));
}

//==============================================================================
void SolvLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                       int x, int y, int width, int height,
                                       float sliderPos,
                                       float rotaryStartAngle,
                                       float rotaryEndAngle,
                                       juce::Slider& slider)
{
    // ── Draw name label at top of rotary area ──
    float nameHeight = 0.0f;
    auto name = slider.getName();
    if (name.isNotEmpty() && height > 40)
    {
        nameHeight = 14.0f;
        auto labelColour = slider.findColour(juce::Slider::rotarySliderFillColourId);
        if (labelColour.isTransparent())
            labelColour = juce::Colours::white;
        g.setColour(labelColour.withAlpha(0.85f));
        g.setFont(juce::Font(juce::FontOptions(typefaceRegular).withHeight(13.0f)));
        g.drawText(name, x, y, width, static_cast<int>(nameHeight),
                   juce::Justification::centred, false);
    }

    // Adjust bounds below the name
    auto bounds = juce::Rectangle<float>(static_cast<float>(x),
                                          static_cast<float>(y) + nameHeight,
                                          static_cast<float>(width),
                                          static_cast<float>(height) - nameHeight).reduced(4.0f);
    auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto centreX = bounds.getCentreX();
    auto centreY = bounds.getCentreY();
    auto rx = centreX - radius;
    auto ry = centreY - radius;
    auto rw = radius * 2.0f;
    auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // ── Draw knob SVG base ──
    if (knobBase != nullptr)
    {
        knobBase->drawWithin(g, juce::Rectangle<float>(rx, ry, rw, rw),
                             juce::RectanglePlacement::centred, 1.0f);
    }
    else
    {
        // Fallback: dark circle
        g.setColour(juce::Colour(0xff28231e));
        g.fillEllipse(rx, ry, rw, rw);
    }

    // ── Outline arc (track) ──
    auto arcRadius = radius - 4.0f;
    juce::Path backgroundArc;
    backgroundArc.addCentredArc(centreX, centreY, arcRadius, arcRadius,
                                0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff4a4238));
    g.strokePath(backgroundArc, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));

    // ── Value arc (filled portion) ──
    if (slider.isEnabled())
    {
        auto fillColour = slider.findColour(juce::Slider::rotarySliderFillColourId);
        if (fillColour.isTransparent())
            fillColour = juce::Colour(0xff68b0a0); // default accent (muted teal)

        juce::Path valueArc;
        valueArc.addCentredArc(centreX, centreY, arcRadius, arcRadius,
                               0.0f, rotaryStartAngle, angle, true);

        g.setColour(fillColour);
        g.strokePath(valueArc, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));

        // ── Glow on the value arc ──
        g.setColour(fillColour.withAlpha(0.15f));
        g.strokePath(valueArc, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
    }

    // ── Pointer / indicator line ──
    auto pointerLength = radius * 0.5f;
    auto pointerThickness = 2.0f;
    juce::Path pointer;
    pointer.addRectangle(-pointerThickness * 0.5f, -radius + 6.0f, pointerThickness, pointerLength);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));

    auto thumbColour = slider.findColour(juce::Slider::thumbColourId);
    if (thumbColour.isTransparent())
        thumbColour = juce::Colours::white;
    g.setColour(thumbColour);
    g.fillPath(pointer);

    // ── Centre dot ──
    g.setColour(juce::Colour(0xff4a4238));
    g.fillEllipse(centreX - 3.0f, centreY - 3.0f, 6.0f, 6.0f);
}

//==============================================================================
void SolvLookAndFeel::drawLinearSlider(juce::Graphics& g,
                                       int x, int y, int width, int height,
                                       float sliderPos, float minSliderPos, float maxSliderPos,
                                       juce::Slider::SliderStyle style,
                                       juce::Slider& slider)
{
    if (style == juce::Slider::LinearHorizontal)
    {
        auto trackY = static_cast<float>(y + height / 2);
        auto trackHeight = 3.0f;
        auto left = static_cast<float>(x);
        auto right = static_cast<float>(x + width);

        // Track background
        g.setColour(juce::Colour(0xff4a4238));
        g.fillRoundedRectangle(left, trackY - trackHeight * 0.5f,
                               right - left, trackHeight, trackHeight * 0.5f);

        // Filled portion
        auto fillColour = slider.findColour(juce::Slider::trackColourId);
        if (fillColour.isTransparent())
            fillColour = juce::Colour(0xff68b0a0);

        g.setColour(fillColour);
        g.fillRoundedRectangle(left, trackY - trackHeight * 0.5f,
                               sliderPos - left, trackHeight, trackHeight * 0.5f);

        // Glow
        g.setColour(fillColour.withAlpha(0.2f));
        g.fillRoundedRectangle(left, trackY - trackHeight,
                               sliderPos - left, trackHeight * 2.0f, trackHeight);

        // Rounded thumb
        auto thumbWidth = 12.0f;
        auto thumbHeight = static_cast<float>(height) * 0.65f;
        auto thumbColour = slider.findColour(juce::Slider::thumbColourId);
        if (thumbColour.isTransparent())
            thumbColour = fillColour;

        g.setColour(thumbColour);
        g.fillRoundedRectangle(sliderPos - thumbWidth * 0.5f,
                               trackY - thumbHeight * 0.5f,
                               thumbWidth, thumbHeight, 4.0f);

        // Thumb highlight
        g.setColour(juce::Colours::white.withAlpha(0.15f));
        g.fillRoundedRectangle(sliderPos - thumbWidth * 0.5f + 2.0f,
                               trackY - thumbHeight * 0.5f + 2.0f,
                               thumbWidth - 4.0f, thumbHeight * 0.35f, 2.0f);
    }
    else
    {
        // Vertical or other styles: fall back to parent
        LookAndFeel_V4::drawLinearSlider(g, x, y, width, height,
                                          sliderPos, minSliderPos, maxSliderPos,
                                          style, slider);
    }
}

//==============================================================================
void SolvLookAndFeel::drawToggleButton(juce::Graphics& g,
                                       juce::ToggleButton& button,
                                       bool shouldDrawButtonAsHighlighted,
                                       bool /*shouldDrawButtonAsDown*/)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(2.0f);
    auto isOn = button.getToggleState();

    // ── Power-button vector style ─────────────────────────────────────────
    if (button.getName() == "power")
    {
        auto tickColour = button.findColour(juce::ToggleButton::tickColourId);
        if (tickColour.isTransparent()) tickColour = juce::Colour(0xff68b0a0);

        auto side   = juce::jmin(bounds.getWidth(), bounds.getHeight());
        auto centre = bounds.getCentre();
        auto r      = side * 0.28f;   // ring radius (~33% smaller)
        auto stroke = side * 0.064f;  // line thickness, scales with size

        auto ringColour = isOn ? tickColour : juce::Colour(0xff706050);
        auto lineColour = isOn ? tickColour : juce::Colour(0xff807060);

        // Glow / fill when on
        if (isOn)
        {
            g.setColour(tickColour.withAlpha(0.13f));
            g.fillEllipse(centre.x - r - stroke, centre.y - r - stroke,
                          (r + stroke) * 2.0f, (r + stroke) * 2.0f);
        }

        // Arc: nearly full circle, gap at the top (~64°)
        // addCentredArc uses 0 = 12 o'clock, clockwise
        const float gapHalfAngle = juce::MathConstants<float>::pi * 0.18f; // ~32° each side
        const float startAngle   =  gapHalfAngle;                          // just clockwise of top
        const float endAngle     =  juce::MathConstants<float>::twoPi - gapHalfAngle; // just counter-clockwise of top

        juce::Path arc;
        arc.addCentredArc(centre.x, centre.y, r, r, 0.0f, startAngle, endAngle, true);
        g.setColour(ringColour);
        g.strokePath(arc, juce::PathStrokeType(stroke, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

        // Glow on arc when on
        if (isOn)
        {
            g.setColour(tickColour.withAlpha(0.2f));
            g.strokePath(arc, juce::PathStrokeType(stroke * 2.8f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        }

        // Vertical line through the gap — starts at ring surface, ends at circle centre
        auto lineTop    = centre.y - r - stroke * 0.5f;
        auto lineBottom = centre.y;
        juce::Path line;
        line.startNewSubPath(centre.x, lineTop);
        line.lineTo(centre.x, lineBottom);
        g.setColour(lineColour);
        g.strokePath(line, juce::PathStrokeType(stroke, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
        if (isOn)
        {
            g.setColour(tickColour.withAlpha(0.25f));
            g.strokePath(line, juce::PathStrokeType(stroke * 2.8f, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));
        }

        if (shouldDrawButtonAsHighlighted)
        {
            g.setColour(juce::Colours::white.withAlpha(0.07f));
            g.fillEllipse(centre.x - r - stroke, centre.y - r - stroke,
                          (r + stroke) * 2.0f, (r + stroke) * 2.0f);
        }
        return;
    }

    // ── Pill-style toggle (default) ───────────────────────────────────────
    auto tickColour = button.findColour(juce::ToggleButton::tickColourId);
    if (tickColour.isTransparent())
        tickColour = juce::Colour(0xff68b0a0);

    // Pill background
    auto pillBounds = bounds.withWidth(juce::jmin(bounds.getWidth(), 42.0f))
                            .withHeight(juce::jmin(bounds.getHeight(), 22.0f));
    pillBounds.setCentre(bounds.getCentreX(), bounds.getCentreY());

    auto cornerRadius = pillBounds.getHeight() * 0.5f;

    // Outline
    g.setColour(isOn ? tickColour : juce::Colour(0xff504840));
    g.drawRoundedRectangle(pillBounds, cornerRadius, 1.5f);

    // Fill when on
    if (isOn)
    {
        g.setColour(tickColour.withAlpha(0.25f));
        g.fillRoundedRectangle(pillBounds, cornerRadius);

        // Glow
        g.setColour(tickColour.withAlpha(0.1f));
        g.fillRoundedRectangle(pillBounds.expanded(2.0f), cornerRadius + 2.0f);
    }

    // Indicator dot
    auto dotRadius = pillBounds.getHeight() * 0.3f;
    auto dotX = isOn ? pillBounds.getRight() - dotRadius * 2.0f - 4.0f
                     : pillBounds.getX() + 4.0f;
    auto dotY = pillBounds.getCentreY() - dotRadius;

    g.setColour(isOn ? tickColour : juce::Colours::grey);
    g.fillEllipse(dotX, dotY, dotRadius * 2.0f, dotRadius * 2.0f);

    // Label text
    auto textBounds = bounds;
    textBounds.removeFromLeft(pillBounds.getWidth() + 6.0f);
    if (textBounds.getWidth() > 10)
    {
        g.setColour(button.findColour(juce::ToggleButton::textColourId));
        g.setFont(juce::Font(juce::FontOptions(typefaceRegular).withHeight(13.0f)));
        g.drawText(button.getButtonText(), textBounds,
                   juce::Justification::centredLeft, true);
    }

    // Hover highlight
    if (shouldDrawButtonAsHighlighted)
    {
        g.setColour(juce::Colours::white.withAlpha(0.05f));
        g.fillRoundedRectangle(pillBounds, cornerRadius);
    }
}

//==============================================================================
void SolvLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                           juce::Button& button,
                                           const juce::Colour& backgroundColour,
                                           bool shouldDrawButtonAsHighlighted,
                                           bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    auto cornerRadius = 6.0f;

    auto baseColour = backgroundColour;
    if (shouldDrawButtonAsDown)
        baseColour = baseColour.brighter(0.15f);
    else if (shouldDrawButtonAsHighlighted)
        baseColour = baseColour.brighter(0.08f);

    // Gradient fill
    juce::ColourGradient gradient(baseColour.brighter(0.05f), bounds.getX(), bounds.getY(),
                                   baseColour.darker(0.1f), bounds.getX(), bounds.getBottom(),
                                   false);
    g.setGradientFill(gradient);
    g.fillRoundedRectangle(bounds, cornerRadius);

    // Border
    g.setColour(baseColour.brighter(0.2f).withAlpha(0.5f));
    g.drawRoundedRectangle(bounds, cornerRadius, 1.0f);
}

//==============================================================================
void SolvLookAndFeel::drawComboBox(juce::Graphics& g,
                                   int width, int height,
                                   bool isButtonDown,
                                   int /*buttonX*/, int /*buttonY*/,
                                   int /*buttonW*/, int /*buttonH*/,
                                   juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width),
                                          static_cast<float>(height)).reduced(1.0f);
    auto cornerRadius = 5.0f;

    // Background
    auto bgColour = box.findColour(juce::ComboBox::backgroundColourId);
    g.setColour(isButtonDown ? bgColour.brighter(0.1f) : bgColour);
    g.fillRoundedRectangle(bounds, cornerRadius);

    // Border
    g.setColour(box.findColour(juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle(bounds, cornerRadius, 1.0f);

    // Arrow
    auto arrowZone = bounds.removeFromRight(bounds.getHeight()).reduced(8.0f);
    juce::Path arrow;
    arrow.addTriangle(arrowZone.getX(), arrowZone.getCentreY() - 3.0f,
                      arrowZone.getRight(), arrowZone.getCentreY() - 3.0f,
                      arrowZone.getCentreX(), arrowZone.getCentreY() + 3.0f);
    g.setColour(box.findColour(juce::ComboBox::arrowColourId));
    g.fillPath(arrow);
}

//==============================================================================
void SolvLookAndFeel::drawLabel(juce::Graphics& g, juce::Label& label)
{
    g.fillAll(label.findColour(juce::Label::backgroundColourId));

    if (!label.isBeingEdited())
    {
        auto textColour = label.findColour(juce::Label::textColourId);
        auto font = label.getFont();

        // Use Chakra Petch for the label
        if (font.isBold())
            font = juce::Font(juce::FontOptions(typefaceBold).withHeight(font.getHeight()));
        else
            font = juce::Font(juce::FontOptions(typefaceRegular).withHeight(font.getHeight()));

        g.setColour(textColour);
        g.setFont(font);

        auto textArea = getLabelBorderSize(label).subtractedFrom(label.getLocalBounds());
        g.drawFittedText(label.getText(), textArea, label.getJustificationType(),
                         juce::jmax(1, static_cast<int>(static_cast<float>(textArea.getHeight()) / font.getHeight())),
                         label.getMinimumHorizontalScale());
    }

    // Outline
    g.setColour(label.findColour(juce::Label::outlineColourId));
}
