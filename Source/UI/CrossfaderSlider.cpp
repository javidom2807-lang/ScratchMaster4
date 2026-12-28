#include "CrossfaderSlider.h"
#include "Theme.h"
#include <algorithm>
#include <cmath>

namespace sm4
{

CrossfaderSlider::CrossfaderSlider()
{
    setRepaintsOnMouseActivity(true);
}

void CrossfaderSlider::setLiveFaderValue(float val)
{
    if (!isDragging && !manualOverride)
    {
        if (std::abs(displayValue - val) > 0.004f)
        {
            displayValue = std::clamp(val, 0.0f, 1.0f);
            repaint();
        }
    }
}

void CrossfaderSlider::setManualMode(bool isManual)
{
    manualOverride = isManual;
    repaint();
}

float CrossfaderSlider::valueFromMouseX(float x) const noexcept
{
    const float trackLeft = 10.0f;
    const float trackRight = static_cast<float>(getWidth()) - 10.0f;
    const float span = std::max(1.0f, trackRight - trackLeft);
    return std::clamp((x - trackLeft) / span, 0.0f, 1.0f);
}

void CrossfaderSlider::mouseDown(const juce::MouseEvent& e)
{
    isDragging = true;
    manualOverride = true;
    displayValue = valueFromMouseX(e.position.x);
    if (onManualFaderChange)
        onManualFaderChange(displayValue, true);
    repaint();
}

void CrossfaderSlider::mouseDrag(const juce::MouseEvent& e)
{
    if (!isDragging) return;
    displayValue = valueFromMouseX(e.position.x);
    if (onManualFaderChange)
        onManualFaderChange(displayValue, true);
    repaint();
}

void CrossfaderSlider::mouseUp(const juce::MouseEvent&)
{
    isDragging = false;
    // Automatically hand control back to live AI DJ on release
    manualOverride = false;
    if (onManualFaderChange)
        onManualFaderChange(displayValue, false);
    repaint();
}

void CrossfaderSlider::mouseDoubleClick(const juce::MouseEvent&)
{
    manualOverride = false;
    if (onManualFaderChange)
        onManualFaderChange(displayValue, false);
    repaint();
}

void CrossfaderSlider::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setFont(theme::makeFont(12.0f, true));
    g.setColour(theme::textPrimary.withAlpha(0.92f));
    g.drawText("X-FADER", 0, 2, getWidth(), 18, juce::Justification::centred, false);

    const float trackLeft = 12.0f;
    const float trackRight = bounds.getWidth() - 12.0f;
    const float trackW = trackRight - trackLeft;
    const float trackY = 40.0f;

    // Tick marks above & below track
    g.setColour(theme::textMuted.withAlpha(0.55f));
    for (int i = 0; i <= 10; ++i)
    {
        const float tx = trackLeft + trackW * (static_cast<float>(i) / 10.0f);
        const float h = (i == 0 || i == 5 || i == 10) ? 7.0f : 4.5f;
        g.drawLine(tx, trackY - 12.0f - (h - 4.5f), tx, trackY - 7.0f, 1.1f);
        g.drawLine(tx, trackY + 7.0f, tx, trackY + 12.0f + (h - 4.5f), 1.1f);
    }

    // Track recess
    g.setColour(theme::bgScope);
    g.fillRoundedRectangle(trackLeft, trackY - 3.0f, trackW, 6.0f, 3.0f);

    // Glowing cyan active bar from left to cap
    const float capX = trackLeft + displayValue * trackW;
    const float glowW = std::max(0.0f, capX - trackLeft);
    if (glowW > 1.0f)
    {
        g.setColour(theme::cyan.withAlpha(0.24f));
        g.fillRoundedRectangle(trackLeft, trackY - 6.0f, glowW, 12.0f, 4.0f);
        g.setColour(theme::cyan);
        g.fillRoundedRectangle(trackLeft, trackY - 2.0f, glowW, 4.0f, 2.0f);
    }

    // Metallic fader cap with cyan center slit
    const juce::Rectangle<float> cap(capX - 6.5f, trackY - 15.0f, 13.0f, 30.0f);
    g.setColour(juce::Colours::black.withAlpha(0.6f));
    g.fillRoundedRectangle(cap.translated(0.0f, 2.0f), 3.0f);

    juce::ColourGradient capGrad(theme::knobCapTop.brighter(0.25f), cap.getX(), cap.getY(),
                                 theme::knobCapBot, cap.getRight(), cap.getBottom(), false);
    g.setGradientFill(capGrad);
    g.fillRoundedRectangle(cap, 3.0f);
    g.setColour(theme::borderBright.brighter(0.35f));
    g.drawRoundedRectangle(cap, 3.0f, 1.0f);

    // Center neon indicator stripe on cap
    g.setColour(theme::cyan);
    g.fillRect(capX - 1.2f, cap.getY() + 4.0f, 2.4f, cap.getHeight() - 8.0f);
}

} // namespace sm4
