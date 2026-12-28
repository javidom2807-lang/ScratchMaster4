#include "ScratchLookAndFeel.h"
#include "Theme.h"
#include <cmath>

namespace sm4
{

ScratchLookAndFeel::ScratchLookAndFeel()
{
    setColour(juce::ComboBox::backgroundColourId, theme::bgControl);
    setColour(juce::ComboBox::textColourId, theme::textPrimary);
    setColour(juce::ComboBox::outlineColourId, theme::borderBright);
    setColour(juce::ComboBox::arrowColourId, theme::textSecondary);
    setColour(juce::PopupMenu::backgroundColourId, theme::bgPanel);
    setColour(juce::PopupMenu::textColourId, theme::textPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, theme::cyan.withAlpha(0.20f));
    setColour(juce::PopupMenu::highlightedTextColourId, theme::cyan);
}

void ScratchLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                                      int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                      juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
    g.setColour(theme::bgControl);
    g.fillRoundedRectangle(r, 6.0f);
    g.setColour(box.hasKeyboardFocus(true) ? theme::cyan.withAlpha(0.7f) : theme::borderBright);
    g.drawRoundedRectangle(r, 6.0f, 1.0f);

    // Dual up/down chevron + subtle right caret matching reference
    const float cx = static_cast<float>(width) - 22.0f;
    const float cy = static_cast<float>(height) * 0.5f;
    juce::Path p;
    p.startNewSubPath(cx - 3.5f, cy - 2.0f);
    p.lineTo(cx, cy - 5.5f);
    p.lineTo(cx + 3.5f, cy - 2.0f);
    p.startNewSubPath(cx - 3.5f, cy + 2.0f);
    p.lineTo(cx, cy + 5.5f);
    p.lineTo(cx + 3.5f, cy + 2.0f);
    g.setColour(theme::textSecondary);
    g.strokePath(p, juce::PathStrokeType(1.3f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
}

void ScratchLookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    label.setBounds(10, 1, box.getWidth() - 36, box.getHeight() - 2);
    label.setFont(theme::makeFont(13.5f, false));
}

void ScratchLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                              const juce::Colour& backgroundColour,
                                              bool shouldDrawButtonAsHighlighted,
                                              bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    const float corner = 6.0f;
    const bool isOn = button.getToggleState();
    auto base = backgroundColour;

    if (base.isTransparent())
        base = theme::bgControl;

    if (shouldDrawButtonAsDown)
        base = base.darker(0.18f);
    else if (shouldDrawButtonAsHighlighted)
        base = base.brighter(0.14f);

    // Subtle neon outer glow when active or highlighted cyan button
    if (isOn || base.getPerceivedBrightness() > 0.55f)
    {
        g.setColour(base.withAlpha(0.22f));
        g.fillRoundedRectangle(bounds.expanded(2.0f), corner + 2.0f);
    }

    g.setColour(base);
    g.fillRoundedRectangle(bounds, corner);

    const auto borderCol = isOn ? theme::cyan.withAlpha(0.85f)
                                : (shouldDrawButtonAsHighlighted ? theme::borderBright.brighter(0.25f) : theme::borderBright);
    g.setColour(borderCol);
    g.drawRoundedRectangle(bounds, corner, 1.1f);
}

void ScratchLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                        bool /*shouldDrawButtonAsHighlighted*/,
                                        bool /*shouldDrawButtonAsDown*/)
{
    g.setFont(theme::makeFont(12.5f, true));
    const auto col = button.findColour(button.getToggleState()
                                       ? juce::TextButton::textColourOnId
                                       : juce::TextButton::textColourOffId);
    g.setColour(col.withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.45f));
    g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(6, 2),
                     juce::Justification::centred, 1);
}

void ScratchLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    g.fillAll(theme::bgPanel);
    g.setColour(theme::borderBright);
    g.drawRect(0, 0, width, height, 1);
}

void ScratchLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                                           bool isSeparator, bool isActive, bool isHighlighted,
                                           bool isTicked, bool /*hasSubMenu*/,
                                           const juce::String& text, const juce::String& /*shortcutKeyText*/,
                                           const juce::Drawable* /*icon*/, const juce::Colour* /*textColour*/)
{
    if (isSeparator)
    {
        g.setColour(theme::borderSubtle);
        g.fillRect(area.reduced(8, 0).withHeight(1).withY(area.getCentreY()));
        return;
    }

    if (isHighlighted && isActive)
    {
        g.setColour(theme::cyan.withAlpha(0.18f));
        g.fillRoundedRectangle(area.reduced(3, 1).toFloat(), 4.0f);
    }

    g.setFont(theme::makeFont(13.0f, isTicked));
    g.setColour(isTicked ? theme::cyan : (isHighlighted ? theme::textPrimary : theme::textSecondary));
    g.drawFittedText(text, area.reduced(12, 0), juce::Justification::centredLeft, 1);
}

void ScratchLookAndFeel::drawGlowingKnob(juce::Graphics& g,
                                         juce::Rectangle<float> bounds,
                                         float sliderPosProportional,
                                         float startAngle,
                                         float endAngle,
                                         juce::Colour accent,
                                         float arcThickness)
{
    const auto centre = bounds.getCentre();
    const float outerRadius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.46f;
    const float arcRadius = outerRadius - arcThickness * 0.5f;
    const float capRadius = arcRadius - arcThickness * 1.15f - 3.5f;
    const float angle = startAngle + sliderPosProportional * (endAngle - startAngle);

    // Track groove arc
    juce::Path track;
    track.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
    g.setColour(theme::borderSubtle.darker(0.25f));
    g.strokePath(track, juce::PathStrokeType(arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active neon halo glow + crisp value arc
    if (sliderPosProportional > 0.002f)
    {
        juce::Path valArc;
        valArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, angle, true);

        g.setColour(accent.withAlpha(0.14f));
        g.strokePath(valArc, juce::PathStrokeType(arcThickness + 8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour(accent.withAlpha(0.32f));
        g.strokePath(valArc, juce::PathStrokeType(arcThickness + 3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour(accent);
        g.strokePath(valArc, juce::PathStrokeType(arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Outer recessed bezel shadow
    g.setColour(juce::Colours::black.withAlpha(0.65f));
    g.fillEllipse(centre.x - capRadius - 3.0f, centre.y - capRadius - 2.0f,
                  (capRadius + 3.0f) * 2.0f, (capRadius + 3.0f) * 2.0f);

    // Brushed metallic dial cap
    juce::ColourGradient capGrad(theme::knobCapTop, centre.x - capRadius * 0.4f, centre.y - capRadius * 0.6f,
                                 theme::knobCapBot, centre.x + capRadius * 0.5f, centre.y + capRadius * 0.7f, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(centre.x - capRadius, centre.y - capRadius, capRadius * 2.0f, capRadius * 2.0f);

    // Subtle specular rim ring
    g.setColour(juce::Colours::white.withAlpha(0.14f));
    g.drawEllipse(centre.x - capRadius + 1.0f, centre.y - capRadius + 1.0f,
                  (capRadius - 1.0f) * 2.0f, (capRadius - 1.0f) * 2.0f, 1.1f);

    // Inner recessed face
    const float innerR = capRadius * 0.80f;
    juce::ColourGradient innerGrad(theme::knobCapBot.brighter(0.08f), centre.x, centre.y - innerR,
                                   theme::knobCapBot.darker(0.25f), centre.x, centre.y + innerR, false);
    g.setGradientFill(innerGrad);
    g.fillEllipse(centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);

    // Glowing indicator needle
    const float dirX = std::sin(angle);
    const float dirY = -std::cos(angle);
    const float p0x = centre.x + dirX * (innerR * 0.28f);
    const float p0y = centre.y + dirY * (innerR * 0.28f);
    const float p1x = centre.x + dirX * (capRadius * 0.90f);
    const float p1y = centre.y + dirY * (capRadius * 0.90f);

    g.setColour(accent.withAlpha(0.45f));
    g.drawLine(p0x, p0y, p1x, p1y, 4.2f);
    g.setColour(accent.brighter(0.35f));
    g.drawLine(p0x, p0y, p1x, p1y, 2.0f);
}

} // namespace sm4
