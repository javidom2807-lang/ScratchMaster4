#include "GlowKnob.h"
#include "ScratchLookAndFeel.h"
#include "Theme.h"

namespace sm4
{

GlowKnob::GlowKnob(const juce::String& titleText,
                   juce::Colour accentColour,
                   bool isLarge,
                   const juce::String& valueSuffix,
                   KnobDecoration decoration)
    : title(titleText)
    , accent(accentColour)
    , large(isLarge)
    , suffix(valueSuffix)
    , deco(decoration)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f,
                               true);
    slider.setAlpha(0.0f); // invisible interaction layer; rendered custom in paint()
    slider.onValueChange = [this] { repaint(); };
    addAndMakeVisible(slider);
}

void GlowKnob::resized()
{
    slider.setBounds(getLocalBounds());
}

void GlowKnob::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const float titleH = large ? 22.0f : 16.0f;
    const float valueH = large ? 22.0f : 0.0f;

    // Title
    g.setFont(theme::makeFont(large ? 12.5f : 10.5f, true));
    g.setColour(theme::textPrimary.withAlpha(0.92f));
    g.drawText(title, 0, 0, getWidth(), static_cast<int>(titleH), juce::Justification::centred, false);

    // Rotary knob area
    const float knobSize = juce::jmin(bounds.getWidth() - (large ? 22.0f : 8.0f),
                                      bounds.getHeight() - titleH - valueH - 4.0f);
    const juce::Rectangle<float> knobArea(bounds.getCentreX() - knobSize * 0.5f,
                                          titleH + (bounds.getHeight() - titleH - valueH - knobSize) * 0.5f,
                                          knobSize, knobSize);

    const float prop = static_cast<float>(slider.valueToProportionOfLength(slider.getValue()));
    const float startAngle = juce::MathConstants<float>::pi * 1.25f;
    const float endAngle = juce::MathConstants<float>::pi * 2.75f;

    ScratchLookAndFeel::drawGlowingKnob(g, knobArea, prop, startAngle, endAngle, accent, large ? 4.4f : 2.6f);
    drawDecorationIcons(g, knobArea);

    if (large)
    {
        juce::String text;
        if (suffix == "%")
            text = juce::String(juce::roundToInt(slider.getValue())) + "%";
        else
            text = juce::String(slider.getValue(), 2) + suffix;

        g.setFont(theme::makeFont(14.0f, true));
        g.setColour(accent);
        g.drawText(text, 0, static_cast<int>(bounds.getHeight() - valueH),
                   getWidth(), static_cast<int>(valueH), juce::Justification::centred, false);
    }
}

void GlowKnob::drawDecorationIcons(juce::Graphics& g, juce::Rectangle<float> knobArea) const
{
    if (deco == KnobDecoration::CutCurveIcons)
    {
        g.setColour(theme::purple.withAlpha(0.75f));
        const float y = knobArea.getBottom() - 10.0f;

        // Left: smooth soft curve
        juce::Path softP;
        const float lx = knobArea.getX() - 14.0f;
        softP.startNewSubPath(lx, y + 6.0f);
        softP.cubicTo(lx + 7.0f, y + 6.0f, lx + 8.0f, y - 6.0f, lx + 14.0f, y - 6.0f);
        g.strokePath(softP, juce::PathStrokeType(1.6f));

        // Right: sharp battle cut curve
        juce::Path sharpP;
        const float rx = knobArea.getRight() + 0.0f;
        sharpP.startNewSubPath(rx, y - 6.0f);
        sharpP.cubicTo(rx + 2.0f, y + 5.0f, rx + 5.0f, y + 6.0f, rx + 14.0f, y + 6.0f);
        g.strokePath(sharpP, juce::PathStrokeType(1.6f));
    }
    else if (deco == KnobDecoration::HumanizeIcons)
    {
        g.setColour(theme::textSecondary.withAlpha(0.7f));
        g.setFont(theme::makeFont(11.0f, false));
        // Subtle tiny geometric waveform / note marks flanking knob
        const float lx = knobArea.getX() - 10.0f;
        const float rx = knobArea.getRight() + 10.0f;
        const float ty = knobArea.getY() + 14.0f;
        const float by = knobArea.getBottom() - 10.0f;

        // Top-left mini dot+stem note
        g.fillEllipse(lx - 4.0f, ty + 2.0f, 4.5f, 3.5f);
        g.drawLine(lx, ty + 3.5f, lx, ty - 5.0f, 1.2f);
        g.drawLine(lx, ty - 5.0f, lx + 4.0f, ty - 3.5f, 1.2f);

        // Top-right mini waveform pulse
        juce::Path wave;
        wave.startNewSubPath(rx - 6.0f, ty);
        wave.lineTo(rx - 3.0f, ty);
        wave.lineTo(rx - 1.0f, ty - 4.5f);
        wave.lineTo(rx + 1.5f, ty + 4.5f);
        wave.lineTo(rx + 3.5f, ty);
        wave.lineTo(rx + 6.0f, ty);
        g.strokePath(wave, juce::PathStrokeType(1.2f));

        // Bottom-left organic dot leaf
        g.drawEllipse(lx - 4.5f, by - 4.0f, 6.5f, 4.5f, 1.1f);
        // Bottom-right pendulum arc
        juce::Path swing;
        swing.addCentredArc(rx, by - 2.0f, 5.0f, 5.0f, 0.0f, 2.2f, 4.1f, true);
        g.strokePath(swing, juce::PathStrokeType(1.1f));
    }
    else if (deco == KnobDecoration::MinusPlus)
    {
        g.setFont(theme::makeFont(12.0f, true));
        g.setColour(theme::textMuted);
        g.drawText("-", static_cast<int>(knobArea.getX() - 10.0f), static_cast<int>(knobArea.getBottom() - 14.0f),
                   12, 12, juce::Justification::centred, false);
        g.drawText("+", static_cast<int>(knobArea.getRight() - 2.0f), static_cast<int>(knobArea.getBottom() - 14.0f),
                   12, 12, juce::Justification::centred, false);
    }
}

} // namespace sm4
