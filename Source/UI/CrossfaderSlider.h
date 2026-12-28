#pragma once

#include <JuceHeader.h>
#include <functional>

namespace sm4
{

/**
 * Horizontal glowing cyan X-Fader animated live by the audio engine's crossfader value.
 * Supports drag override for manual battle fader cuts; double-click returns to auto mode.
 */
class CrossfaderSlider : public juce::Component
{
public:
    CrossfaderSlider();

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;

    void setLiveFaderValue(float val);
    void setManualMode(bool isManual);

    std::function<void(float, bool)> onManualFaderChange;

private:
    float valueFromMouseX(float x) const noexcept;

    float displayValue = 0.5f;
    bool manualOverride = false;
    bool isDragging = false;
};

} // namespace sm4
