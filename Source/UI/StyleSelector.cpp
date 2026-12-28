#include "StyleSelector.h"
#include "ScratchLookAndFeel.h"
#include "Theme.h"
#include <algorithm>
#include <cmath>

namespace sm4
{

StyleSelector::StyleSelector()
{
    const char* labels[kNumStyles] = { "BOOM\nBAP", "RAP\nGROOVE", "BATTLE\nAGG.", "STREET\nCUTS" };

    for (int i = 0; i < kNumStyles; ++i)
    {
        auto& btn = styleButtons[static_cast<size_t>(i)];
        btn.setButtonText(labels[i]);
        btn.setClickingTogglesState(false);
        btn.setColour(juce::TextButton::buttonColourId, theme::bgControl);
        btn.setColour(juce::TextButton::textColourOffId, theme::textSecondary);
        btn.setColour(juce::TextButton::textColourOnId, theme::textPrimary);
        btn.onClick = [this, i]
        {
            setSelectedStyle(i);
            if (onStyleChanged)
                onStyleChanged(i);
        };
        addAndMakeVisible(btn);
    }

    setSelectedStyle(selectedStyle);
}

void StyleSelector::setSelectedStyle(int styleIndex)
{
    selectedStyle = std::clamp(styleIndex, 0, kNumStyles - 1);
    for (int i = 0; i < kNumStyles; ++i)
    {
        auto& btn = styleButtons[static_cast<size_t>(i)];
        const bool isActive = (i == selectedStyle);
        btn.setToggleState(isActive, juce::dontSendNotification);
        btn.setColour(juce::TextButton::buttonColourId,
                      isActive ? theme::bgControl.brighter(0.18f) : theme::bgControl);
        btn.setColour(juce::TextButton::textColourOnId, theme::textPrimary);
        btn.setColour(juce::TextButton::textColourOffId, theme::textSecondary);
    }
    repaint();
}

void StyleSelector::setActivityLevel(float rms, float faderVal)
{
    if (std::abs(rmsLevel - rms) > 0.01f || std::abs(faderLevel - faderVal) > 0.01f)
    {
        rmsLevel = rms;
        faderLevel = faderVal;
        repaint();
    }
}

void StyleSelector::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Subtle top & bottom divider lines matching reference
    g.setColour(theme::borderSubtle);
    g.fillRect(0.0f, 0.0f, bounds.getWidth(), 1.0f);
    g.fillRect(0.0f, bounds.getHeight() - 1.0f, bounds.getWidth(), 1.0f);

    // Label
    g.setFont(theme::makeFont(12.0f, true));
    g.setColour(theme::textPrimary.withAlpha(0.92f));
    g.drawText("STYLE", 0, 10, getWidth(), 18, juce::Justification::centred, false);

    // Left mini rotary style dial with 4 glowing indicator dots
    const juce::Rectangle<float> dialArea(8.0f, bounds.getCentreY() - 22.0f, 52.0f, 52.0f);
    const float prop = static_cast<float>(selectedStyle) / static_cast<float>(kNumStyles - 1);
    const auto accent = (selectedStyle == 0 || selectedStyle == 2) ? theme::cyan : theme::purple;
    ScratchLookAndFeel::drawGlowingKnob(g, dialArea, prop,
                                        juce::MathConstants<float>::pi * 1.45f,
                                        juce::MathConstants<float>::pi * 2.55f,
                                        accent, 2.2f);

    for (int i = 0; i < kNumStyles; ++i)
    {
        const float a = juce::MathConstants<float>::pi * (1.45f + (static_cast<float>(i) / 3.0f) * 1.10f);
        const float dx = dialArea.getCentreX() + std::sin(a) * 28.0f;
        const float dy = dialArea.getCentreY() - std::cos(a) * 28.0f;
        const bool active = (i == selectedStyle);
        g.setColour(active ? accent : theme::textMuted.withAlpha(0.45f));
        g.fillEllipse(dx - 2.3f, dy - 2.3f, 4.6f, 4.6f);
    }

    // Right compact live fader / activity meter graphic
    const float meterX = bounds.getWidth() - 62.0f;
    const float meterW = 54.0f;
    const float meterY = bounds.getCentreY() + 2.0f;

    // Tick marks above & below
    g.setColour(theme::textMuted.withAlpha(0.55f));
    for (int t = 0; t < 6; ++t)
    {
        const float tx = meterX + 4.0f + (meterW - 8.0f) * (static_cast<float>(t) / 5.0f);
        g.drawLine(tx, meterY - 11.0f, tx, meterY - 6.0f, 1.0f);
        g.drawLine(tx, meterY + 12.0f, tx, meterY + 17.0f, 1.0f);
    }

    // Track slot
    g.setColour(theme::bgScope);
    g.fillRoundedRectangle(meterX, meterY - 1.5f, meterW, 9.0f, 4.0f);
    // Active cyan cut bar
    const float activeW = std::clamp(faderLevel, 0.08f, 1.0f) * (meterW - 6.0f);
    g.setColour(theme::cyan.withAlpha(0.35f + 0.55f * rmsLevel));
    g.fillRoundedRectangle(meterX + 3.0f, meterY + 1.0f, activeW, 4.0f, 2.0f);

    // Subtle purple pulse dot below active position
    const float px = meterX + 3.0f + activeW;
    g.setColour(theme::purple.withAlpha(0.45f + 0.55f * rmsLevel));
    g.fillEllipse(px - 2.5f, meterY + 12.5f, 4.5f, 4.5f);
}

void StyleSelector::resized()
{
    const int leftPad = 76;
    const int rightPad = 76;
    const int gap = 10;
    const int availW = getWidth() - leftPad - rightPad;
    const int btnW = (availW - gap * (kNumStyles - 1)) / kNumStyles;
    const int btnH = 44;
    const int y = 34;

    for (int i = 0; i < kNumStyles; ++i)
    {
        styleButtons[static_cast<size_t>(i)].setBounds(leftPad + i * (btnW + gap), y, btnW, btnH);
    }
}

} // namespace sm4
