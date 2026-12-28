#include "TopBar.h"
#include "Theme.h"
#include "../Core/Parameters.h"
#include <cmath>

namespace sm4
{

TopBar::TopBar()
{
    int id = 1;
    for (const auto& preset : params::kFactoryPresets)
        presetBox.addItem(preset.name, id++);
    presetBox.setSelectedId(1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        if (onPresetChanged)
            onPresetChanged(presetBox.getSelectedId() - 1);
    };
    addAndMakeVisible(presetBox);

    rerollButton.setColour(juce::TextButton::buttonColourId, theme::cyan);
    rerollButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff081216));
    rerollButton.setColour(juce::TextButton::textColourOnId, juce::Colour(0xff081216));
    rerollButton.onClick = [this]
    {
        if (onRerollClicked)
            onRerollClicked();
    };
    addAndMakeVisible(rerollButton);

    freezeButton.setClickingTogglesState(true);
    freezeButton.setColour(juce::TextButton::buttonColourId, theme::bgControl);
    freezeButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff143440));
    freezeButton.setColour(juce::TextButton::textColourOffId, theme::textPrimary);
    freezeButton.setColour(juce::TextButton::textColourOnId, theme::cyan);
    freezeButton.onClick = [this]
    {
        if (onFreezeToggled)
            onFreezeToggled(freezeButton.getToggleState());
    };
    addAndMakeVisible(freezeButton);

    sourceButton.setColour(juce::TextButton::buttonColourId, theme::bgControl);
    sourceButton.setColour(juce::TextButton::textColourOffId, theme::textSecondary);
    sourceButton.onClick = [this]
    {
        if (onToggleSourceMode)
            onToggleSourceMode();
    };
    addAndMakeVisible(sourceButton);

    loadSampleButton.setColour(juce::TextButton::buttonColourId, theme::bgControl);
    loadSampleButton.setColour(juce::TextButton::textColourOffId, theme::purple);
    loadSampleButton.onClick = [this]
    {
        if (onLoadSampleClicked)
            onLoadSampleClicked();
    };
    addAndMakeVisible(loadSampleButton);
}

void TopBar::setSelectedPresetIndex(int idx)
{
    presetBox.setSelectedId(idx + 1, juce::dontSendNotification);
}

void TopBar::setFreezeState(bool frozen)
{
    freezeButton.setToggleState(frozen, juce::dontSendNotification);
}

void TopBar::setSourceMode(bool sampleMode, const juce::String& sampleName)
{
    isSampleMode = sampleMode;
    loadedSampleName = sampleName;
    if (sampleMode)
    {
        sourceButton.setButtonText(sampleName.isNotEmpty() ? sampleName.substring(0, 10) : "Sample");
        sourceButton.setColour(juce::TextButton::textColourOffId, theme::cyan);
    }
    else
    {
        sourceButton.setButtonText("Live Input");
        sourceButton.setColour(juce::TextButton::textColourOffId, theme::textSecondary);
    }
    repaint();
}

void TopBar::setBpmAndSync(float bpm, bool hostPlaying)
{
    if (std::abs(displayBpm - bpm) > 0.05f || isHostPlaying != hostPlaying)
    {
        displayBpm = bpm;
        isHostPlaying = hostPlaying;
        repaint();
    }
}

void TopBar::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Dark top header surface + subtle bottom separator
    g.setColour(theme::bgDark.brighter(0.02f));
    g.fillRect(bounds);
    g.setColour(theme::borderSubtle);
    g.fillRect(0.0f, bounds.getHeight() - 1.0f, bounds.getWidth(), 1.0f);

    // Logo: "SCRATCHMASTER 4" with cyan brush swoosh underline
    g.setFont(theme::makeFont(24.0f, true, true));
    g.setColour(theme::textPrimary);
    g.drawText("SCRATCHMASTER", 18, 6, 210, 32, juce::Justification::centredLeft, false);

    g.setFont(theme::makeFont(30.0f, true, true));
    g.setColour(theme::cyan.withAlpha(0.35f));
    g.drawText("4", 224, 2, 34, 38, juce::Justification::centredLeft, false);
    g.setColour(theme::cyan);
    g.drawText("4", 223, 1, 34, 38, juce::Justification::centredLeft, false);

    // Neon cyan brush underline swoosh
    juce::Path swoosh;
    swoosh.startNewSubPath(18.0f, 38.0f);
    swoosh.quadraticTo(82.0f, 33.0f, 148.0f, 36.0f);
    g.setColour(theme::cyan.withAlpha(0.8f));
    g.strokePath(swoosh, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Subtitle
    g.setFont(theme::makeFont(9.5f, false));
    g.setColour(theme::textSecondary);
    g.drawText("LIVE SCRATCH EMULATOR", 58, 36, 175, 14, juce::Justification::centredLeft, false);

    // BPM / Sync indicator on far right
    const auto statusX = static_cast<float>(getWidth()) - 80.0f;
    g.setColour(isHostPlaying ? theme::cyan : theme::textMuted);
    g.fillEllipse(statusX, bounds.getCentreY() - 3.5f, 7.0f, 7.0f);

    g.setFont(theme::makeFont(11.5f, true));
    g.setColour(theme::textSecondary);
    g.drawText(juce::String(juce::roundToInt(displayBpm)) + " BPM",
               static_cast<int>(statusX + 12.0f), 0, 62, getHeight(),
               juce::Justification::centredLeft, false);
}

void TopBar::resized()
{
    const int h = 30;
    const int y = (getHeight() - h) / 2;
    const int w = getWidth();

    const int bpmReserve = 90;
    const int loadW = 50;
    const int sourceW = 86;
    const int freezeW = 82;
    const int rerollW = 122;

    int rightCursor = w - bpmReserve;
    loadSampleButton.setBounds(rightCursor - loadW, y, loadW, h);
    rightCursor -= (loadW + 6);
    sourceButton.setBounds(rightCursor - sourceW, y, sourceW, h);
    rightCursor -= (sourceW + 12);
    freezeButton.setBounds(rightCursor - freezeW, y, freezeW, h);
    rightCursor -= (freezeW + 8);
    rerollButton.setBounds(rightCursor - rerollW, y, rerollW, h);
    rightCursor -= (rerollW + 16);

    const int presetLeft = juce::jmin(310, w / 3);
    const int presetW = juce::jmax(140, juce::jmin(260, rightCursor - presetLeft));
    presetBox.setBounds(rightCursor - presetW, y, presetW, h);
}

} // namespace sm4
