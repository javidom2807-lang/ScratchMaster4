#include "DJCharacterView.h"
#include "Theme.h"
#include "BinaryData.h"
#include <cmath>

namespace sm4
{

DJCharacterView::DJCharacterView(const SharedTelemetry& telemetryRef)
    : telemetry(telemetryRef)
{
    imgBackdrop  = juce::ImageCache::getFromMemory(BinaryData::dj_backdrop_png,   BinaryData::dj_backdrop_pngSize);
    imgBodyHead  = juce::ImageCache::getFromMemory(BinaryData::dj_body_head_png,  BinaryData::dj_body_head_pngSize);
    imgDeckFg    = juce::ImageCache::getFromMemory(BinaryData::dj_deck_fg_png,    BinaryData::dj_deck_fg_pngSize);
    imgHandVinyl = juce::ImageCache::getFromMemory(BinaryData::dj_hand_vinyl_png, BinaryData::dj_hand_vinyl_pngSize);
    imgHandFader = juce::ImageCache::getFromMemory(BinaryData::dj_hand_fader_png, BinaryData::dj_hand_fader_pngSize);
}

void DJCharacterView::updateAnimation()
{
    platterPos   = telemetry.platterPosition.load(std::memory_order_relaxed);
    platterAngle = telemetry.platterAngleRad.load(std::memory_order_relaxed);
    platterVel   = telemetry.platterVelocity.load(std::memory_order_relaxed);
    faderVal     = telemetry.crossfaderValue.load(std::memory_order_relaxed);
    bobPhase     = telemetry.headBobPhase.load(std::memory_order_relaxed);
    rmsEnergy    = telemetry.audioRmsLevel.load(std::memory_order_relaxed);
    repaint();
}

void DJCharacterView::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.fillAll(theme::bgDark);

    // Compute cover-fit square scene rect anchored nicely so DJ fills left panel cleanly
    const float side = juce::jmax(bounds.getWidth(), bounds.getHeight());
    const juce::Rectangle<float> sceneRect(bounds.getCentreX() - side * 0.5f,
                                           bounds.getCentreY() - side * 0.5f,
                                           side, side);

    g.saveState();
    g.reduceClipRegion(getLocalBounds());

    // 0: Background studio, battle mixer, second turntable
    if (imgBackdrop.isValid())
        g.drawImage(imgBackdrop, sceneRect, juce::RectanglePlacement::stretchToFit);

    // Subtle organic head/torso bounce synced to AudioPlayHead BPM beat phase
    const float bounceCurve = std::pow(std::abs(std::sin(bobPhase * juce::MathConstants<float>::pi)), 1.6f);
    const float bobY = bounceCurve * (side * 0.011f) * (0.65f + 0.55f * rmsEnergy);
    const float bobX = std::sin(bobPhase * juce::MathConstants<float>::twoPi) * (side * 0.003f);

    // 1: DJ torso, hoodie, headphones, backwards cap & head
    if (imgBodyHead.isValid())
    {
        const float bw = side * 0.570f;
        const float bh = bw * (static_cast<float>(imgBodyHead.getHeight()) / static_cast<float>(imgBodyHead.getWidth()));
        const float bx = sceneRect.getX() + side * 0.160f + bobX;
        const float by = sceneRect.getY() + side * 0.031f + bobY;
        g.drawImage(imgBodyHead, { bx, by, bw, bh });
    }

    // 2: Foreground deck occluder keeps hoodie pocket naturally behind turntable & mixer
    if (imgDeckFg.isValid())
        g.drawImage(imgDeckFg, sceneRect, juce::RectanglePlacement::stretchToFit);

    // 3: Perspective-projected rotating vinyl neon arcs & cue sticker marker
    drawRotatingVinylOverlay(g, sceneRect);

    // 4: Articulated right hand gliding over vinyl grooves along platterPosition
    if (imgHandVinyl.isValid())
    {
        const float hvw = side * 0.164f;
        const float hvh = hvw * (static_cast<float>(imgHandVinyl.getHeight()) / static_cast<float>(imgHandVinyl.getWidth()));
        // Tangential forward/back vector aligned with perspective vinyl grooves
        const float scratchShiftX = platterPos * (side * 0.022f);
        const float scratchShiftY = platterPos * (side * 0.014f);
        const float hvx = sceneRect.getX() + side * 0.234f + scratchShiftX + bobX * 0.3f;
        const float hvy = sceneRect.getY() + side * 0.394f + scratchShiftY + bobY * 0.35f;
        g.drawImage(imgHandVinyl, { hvx, hvy, hvw, hvh });
    }

    // 5: Articulated left hand translating laterally with live crossfader cut
    if (imgHandFader.isValid())
    {
        const float hfw = side * 0.144f;
        const float hfh = hfw * (static_cast<float>(imgHandFader.getHeight()) / static_cast<float>(imgHandFader.getWidth()));
        const float faderShiftX = (faderVal - 0.5f) * (side * 0.028f);
        const float faderShiftY = (faderVal - 0.5f) * (side * 0.008f);
        const float hfx = sceneRect.getX() + side * 0.651f + faderShiftX + bobX * 0.25f;
        const float hfy = sceneRect.getY() + side * 0.311f + faderShiftY + bobY * 0.30f;
        g.drawImage(imgHandFader, { hfx, hfy, hfw, hfh });
    }

    // 6: Energetic comic motion lines reacting to velocity & beat energy
    drawMotionLines(g, sceneRect, bobY);

    // Subtle right divider shadow blending smoothly into control panel
    juce::ColourGradient edgeShade(juce::Colours::transparentBlack, bounds.getRight() - 28.0f, 0.0f,
                                   theme::bgPanel.withAlpha(0.85f), bounds.getRight(), 0.0f, false);
    g.setGradientFill(edgeShade);
    g.fillRect(bounds.getRight() - 28.0f, 0.0f, 28.0f, bounds.getHeight());

    // Sample drag-and-drop highlight overlay
    if (isDragHovered)
    {
        g.setColour(theme::cyan.withAlpha(0.16f));
        g.fillRect(bounds);
        g.setColour(theme::cyan);
        g.drawRect(bounds.reduced(3.0f), 2.5f);
        g.setFont(theme::makeFont(16.0f, true));
        g.drawText("DROP SAMPLE TO SCRATCH", bounds, juce::Justification::centred, false);
    }

    g.restoreState();
}

void DJCharacterView::drawRotatingVinylOverlay(juce::Graphics& g, juce::Rectangle<float> sceneRect) const
{
    const float side = sceneRect.getWidth();
    const float cx = sceneRect.getX() + side * 0.423f;
    const float cy = sceneRect.getY() + side * 0.533f;
    const float rx = side * 0.214f;
    const float ry = side * 0.102f;

    const float velGlow = std::clamp(std::abs(platterVel) * 0.45f, 0.18f, 0.95f);

    // Perspective-mapped rotating neon groove arcs (cyan & purple)
    for (int a = 0; a < 2; ++a)
    {
        const float baseAngle = platterAngle + static_cast<float>(a) * juce::MathConstants<float>::pi;
        const float rScale = (a == 0) ? 0.80f : 0.62f;
        const auto col = (a == 0) ? theme::cyan : theme::purple;

        juce::Path arc;
        constexpr int kSteps = 18;
        const float span = 1.05f;
        for (int s = 0; s <= kSteps; ++s)
        {
            const float ang = baseAngle + (static_cast<float>(s) / static_cast<float>(kSteps)) * span;
            const float px = cx + std::cos(ang) * rx * rScale;
            const float py = cy + std::sin(ang) * ry * rScale;
            if (s == 0) arc.startNewSubPath(px, py);
            else        arc.lineTo(px, py);
        }

        g.setColour(col.withAlpha(0.18f * velGlow));
        g.strokePath(arc, juce::PathStrokeType(5.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(col.withAlpha(0.75f * velGlow));
        g.strokePath(arc, juce::PathStrokeType(1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Crisp rotating DJ cue tape marker on vinyl label so user literally sees record backspin!
    const float cueAng = platterAngle;
    const float mx0 = cx + std::cos(cueAng) * rx * 0.16f;
    const float my0 = cy + std::sin(cueAng) * ry * 0.16f;
    const float mx1 = cx + std::cos(cueAng) * rx * 0.34f;
    const float my1 = cy + std::sin(cueAng) * ry * 0.34f;
    g.setColour(theme::cyan.withAlpha(0.85f));
    g.drawLine(mx0, my0, mx1, my1, 2.6f);
    g.fillEllipse(mx1 - 2.6f, my1 - 2.0f, 5.2f, 4.0f);
}

void DJCharacterView::drawMotionLines(juce::Graphics& g, juce::Rectangle<float> sceneRect, float bobOffset) const
{
    const float side = sceneRect.getWidth();
    const float energy = std::clamp(rmsEnergy * 0.9f + std::abs(platterVel) * 0.25f, 0.22f, 1.0f);

    g.setColour(theme::textPrimary.withAlpha(0.55f * energy));

    // Left shoulder comic motion arcs
    juce::Path leftArc;
    const float lx = sceneRect.getX() + side * 0.165f;
    const float ly = sceneRect.getY() + side * 0.29f + bobOffset * 0.5f;
    leftArc.startNewSubPath(lx, ly);
    leftArc.quadraticTo(lx - side * 0.025f, ly + side * 0.06f, lx - side * 0.01f, ly + side * 0.11f);
    g.strokePath(leftArc, juce::PathStrokeType(1.6f));

    // Right energetic shout lines beside head
    const float hx = sceneRect.getX() + side * 0.61f;
    const float hy = sceneRect.getY() + side * 0.16f + bobOffset;
    const float len = side * (0.028f + 0.020f * energy);
    g.drawLine(hx, hy - side * 0.015f, hx + len, hy - side * 0.032f, 1.6f);
    g.drawLine(hx + side * 0.004f, hy + side * 0.008f, hx + len * 1.15f, hy + side * 0.010f, 1.6f);
    g.drawLine(hx, hy + side * 0.030f, hx + len * 0.9f, hy + side * 0.050f, 1.6f);
}

bool DJCharacterView::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (const auto& f : files)
    {
        if (f.endsWithIgnoreCase(".wav") || f.endsWithIgnoreCase(".aif")
            || f.endsWithIgnoreCase(".aiff") || f.endsWithIgnoreCase(".flac"))
            return true;
    }
    return false;
}

void DJCharacterView::fileDragEnter(const juce::StringArray&, int, int)
{
    isDragHovered = true;
    repaint();
}

void DJCharacterView::fileDragExit(const juce::StringArray&)
{
    isDragHovered = false;
    repaint();
}

void DJCharacterView::filesDropped(const juce::StringArray& files, int, int)
{
    isDragHovered = false;
    repaint();
    if (files.size() > 0 && onSampleFileDropped)
        onSampleFileDropped(juce::File(files[0]));
}

} // namespace sm4
