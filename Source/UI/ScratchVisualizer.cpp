#include "ScratchVisualizer.h"
#include "Theme.h"
#include <algorithm>
#include <cmath>

namespace sm4
{

ScratchVisualizer::ScratchVisualizer(const SharedTelemetry& telemetryRef, const PhraseDoubleBuffer& phrasesRef)
    : telemetry(telemetryRef)
    , phrases(phrasesRef)
{
}

void ScratchVisualizer::updateSnapshot()
{
    const uint32_t writeIdx = telemetry.scopeWriteIndex.load(std::memory_order_relaxed);
    constexpr uint32_t kNum = 128;

    for (uint32_t i = 0; i < kNum; ++i)
    {
        const uint32_t slot = (writeIdx - kNum + i) & SharedTelemetry::kScopeMask;
        livePlatter[i] = telemetry.scopePlatter[slot].load(std::memory_order_relaxed);
        liveFader[i] = telemetry.scopeFader[slot].load(std::memory_order_relaxed);
    }

    currentTech = static_cast<ScratchTechnique>(telemetry.currentTechniqueId.load(std::memory_order_relaxed));
    nextTech = static_cast<ScratchTechnique>(telemetry.nextTechniqueId.load(std::memory_order_relaxed));
    phraseProgress = telemetry.phraseProgress.load(std::memory_order_relaxed);
    faderValue = telemetry.crossfaderValue.load(std::memory_order_relaxed);
    repaint();
}

void ScratchVisualizer::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Dark recessed screen box
    g.setColour(theme::bgScope);
    g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(theme::borderBright.withAlpha(0.75f));
    g.drawRoundedRectangle(bounds.reduced(0.5f), 8.0f, 1.0f);

    const auto graphArea = bounds.reduced(10.0f, 10.0f).withTrimmedBottom(42.0f);
    const float midY = graphArea.getCentreY();
    const float ampY = graphArea.getHeight() * 0.44f;
    const float playheadX = graphArea.getX() + graphArea.getWidth() * 0.56f;

    // Subtle horizontal zero axis
    g.setColour(theme::borderSubtle.withAlpha(0.55f));
    g.drawLine(graphArea.getX(), midY, graphArea.getRight(), midY, 1.0f);

    // ── Left half: live ring-buffer curves (cyan platter + purple fader) ──
    const float leftW = playheadX - graphArea.getX();
    juce::Path platPath, faderPath;
    for (size_t i = 0; i < livePlatter.size(); ++i)
    {
        const float x = graphArea.getX() + leftW * (static_cast<float>(i) / static_cast<float>(livePlatter.size() - 1));
        const float py = midY - std::clamp(livePlatter[i], -1.0f, 1.0f) * ampY;
        const float fy = midY - (std::clamp(liveFader[i], 0.0f, 1.0f) * 2.0f - 1.0f) * ampY * 0.85f;

        if (i == 0)
        {
            platPath.startNewSubPath(x, py);
            faderPath.startNewSubPath(x, fy);
        }
        else
        {
            platPath.lineTo(x, py);
            faderPath.lineTo(x, fy);
        }
    }

    // Glowing cyan platter line
    g.setColour(theme::cyan.withAlpha(0.20f));
    g.strokePath(platPath, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(theme::cyan);
    g.strokePath(platPath, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Glowing purple crossfader envelope line
    g.setColour(theme::purple.withAlpha(0.22f));
    g.strokePath(faderPath, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(theme::purple);
    g.strokePath(faderPath, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // ── Right half: dashed upcoming Bezier trajectory preview ──
    const PhraseData& phrase = phrases.getActivePhrase();
    const float rightW = graphArea.getRight() - playheadX;
    juce::Path nextPlatPath, nextFaderPath;
    constexpr int kPrevPts = 48;
    for (int i = 0; i < kPrevPts; ++i)
    {
        const float frac = static_cast<float>(i) / static_cast<float>(kPrevPts - 1);
        const float sampleNorm = std::fmod(phraseProgress + frac * 0.35f, 1.0f);
        const int idx = std::clamp(static_cast<int>(sampleNorm * static_cast<float>(PhraseData::kPreviewPoints - 1)),
                                   0, PhraseData::kPreviewPoints - 1);

        const float x = playheadX + rightW * frac;
        const float py = midY - phrase.previewPlatter[static_cast<size_t>(idx)] * ampY;
        const float fy = midY - (phrase.previewFader[static_cast<size_t>(idx)] * 2.0f - 1.0f) * ampY * 0.85f;

        if (i == 0)
        {
            nextPlatPath.startNewSubPath(x, py);
            nextFaderPath.startNewSubPath(x, fy);
        }
        else
        {
            nextPlatPath.lineTo(x, py);
            nextFaderPath.lineTo(x, fy);
        }
    }

    const float dashes[2] = { 4.0f, 3.5f };
    juce::Path dashedPlat, dashedFader;
    juce::PathStrokeType(1.5f).createDashedStroke(dashedPlat, nextPlatPath, dashes, 2);
    juce::PathStrokeType(1.5f).createDashedStroke(dashedFader, nextFaderPath, dashes, 2);

    g.setColour(theme::cyan.withAlpha(0.55f));
    g.fillPath(dashedPlat);
    g.setColour(theme::purple.withAlpha(0.55f));
    g.fillPath(dashedFader);

    // Subtle vertical playhead line
    g.setColour(theme::textPrimary.withAlpha(0.32f));
    g.drawLine(playheadX, graphArea.getY(), playheadX, graphArea.getBottom(), 1.2f);

    // Bottom info bar divider
    const float infoTop = bounds.getBottom() - 42.0f;
    g.setColour(theme::borderSubtle.withAlpha(0.65f));
    g.fillRect(bounds.getX() + 10.0f, infoTop, bounds.getWidth() - 20.0f, 1.0f);

    // "CURRENT TECHNIQUE:" + cyan arrow label (safe UTF-8 arrow)
    g.setFont(theme::makeFont(10.0f, true));
    g.setColour(theme::textSecondary);
    g.drawText("CURRENT TECHNIQUE:", static_cast<int>(bounds.getX() + 12.0f),
               static_cast<int>(infoTop + 5.0f), 160, 14, juce::Justification::centredLeft, false);

    const juce::String techText = juce::String(getTechniqueShortName(currentTech))
                                + juce::String(juce::CharPointer_UTF8(" \xe2\x86\x92 "))
                                + juce::String(getTechniqueShortName(nextTech));

    g.setFont(theme::makeFont(12.5f, true));
    g.setColour(theme::cyan);
    g.drawText(techText, static_cast<int>(bounds.getX() + 12.0f),
               static_cast<int>(infoTop + 19.0f), static_cast<int>(bounds.getWidth() - 96.0f),
               18, juce::Justification::centredLeft, true);

    // Bottom-right mini live X-fader graphic
    const float mx = bounds.getRight() - 72.0f;
    const float mw = 58.0f;
    const float my = infoTop + 21.0f;
    g.setColour(theme::textMuted.withAlpha(0.45f));
    for (int t = 0; t <= 4; ++t)
    {
        const float tx = mx + mw * (static_cast<float>(t) / 4.0f);
        g.drawLine(tx, my - 9.0f, tx, my - 5.0f, 1.0f);
        g.drawLine(tx, my + 5.0f, tx, my + 9.0f, 1.0f);
    }
    g.setColour(theme::borderBright);
    g.fillRoundedRectangle(mx, my - 2.0f, mw, 4.0f, 2.0f);

    const float capX = mx + std::clamp(faderValue, 0.0f, 1.0f) * mw;
    g.setColour(theme::textPrimary.withAlpha(0.85f));
    g.fillRoundedRectangle(capX - 3.0f, my - 7.0f, 6.0f, 14.0f, 2.0f);
}

} // namespace sm4
