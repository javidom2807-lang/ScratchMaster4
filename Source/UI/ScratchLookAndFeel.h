#pragma once

#include <JuceHeader.h>

namespace sm4
{

class ScratchLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ScratchLookAndFeel();

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;

    void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override;
    void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                           bool isSeparator, bool isActive, bool isHighlighted,
                           bool isTicked, bool hasSubMenu,
                           const juce::String& text, const juce::String& shortcutKeyText,
                           const juce::Drawable* icon, const juce::Colour* textColour) override;

    /** Helper to draw neon brushed-metal rotary knob with glowing arc. */
    static void drawGlowingKnob(juce::Graphics& g,
                                juce::Rectangle<float> bounds,
                                float sliderPosProportional,
                                float startAngle,
                                float endAngle,
                                juce::Colour accent,
                                float arcThickness);
};

} // namespace sm4
