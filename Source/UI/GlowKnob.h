#pragma once

#include <JuceHeader.h>

namespace sm4
{

enum class KnobDecoration
{
    None,
    HumanizeIcons,
    CutCurveIcons,
    MinusPlus
};

/**
 * Custom rotary knob with dark brushed metallic cap, neon glowing halo arc,
 * title, formatted percentage/multiplier readout, and optional micro-icons matching reference UI.
 */
class GlowKnob : public juce::Component
{
public:
    GlowKnob(const juce::String& titleText,
             juce::Colour accentColour,
             bool isLarge,
             const juce::String& valueSuffix,
             KnobDecoration decoration = KnobDecoration::None);

    void paint(juce::Graphics& g) override;
    void resized() override;

    juce::Slider& getSlider() noexcept { return slider; }

private:
    void drawDecorationIcons(juce::Graphics& g, juce::Rectangle<float> knobArea) const;

    juce::String title;
    juce::Colour accent;
    bool large;
    juce::String suffix;
    KnobDecoration deco;

    juce::Slider slider;
};

} // namespace sm4
