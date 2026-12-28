#pragma once

#include <JuceHeader.h>
#include "../Core/SharedTelemetry.h"
#include <functional>

namespace sm4
{

/**
 * 60 fps layered cartoon DJ character view driven strictly by lock-free std::atomic telemetry.
 * Layers:
 *  0: Studio backdrop + battle mixer + second turntable (dj_backdrop.png)
 *  1: Animated DJ torso/head bobbing to BPM AudioPlayHead phase (dj_body_head.png)
 *  2: Foreground deck occluder hiding lower hoodie cleanly behind decks (dj_deck_fg.png)
 *  3: Perspective-projected rotating vinyl neon arcs & cue marker synced to platterAngleRad
 *  4: Articulated right hand moving across vinyl grooves following platterPosition (dj_hand_vinyl.png)
 *  5: Articulated left hand shifting laterally following crossfaderValue (dj_hand_fader.png)
 *  6: Dynamic comic motion lines reacting to velocity & RMS energy
 *
 * Also supports drag-and-drop WAV/AIFF/FLAC sample loading directly onto the turntable.
 */
class DJCharacterView : public juce::Component,
                        public juce::FileDragAndDropTarget
{
public:
    explicit DJCharacterView(const SharedTelemetry& telemetryRef);

    void paint(juce::Graphics& g) override;

    /** Called by editor 60 fps timer to sample atomics and repaint smoothly. */
    void updateAnimation();

    // FileDragAndDropTarget
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray&, int, int) override;
    void fileDragExit(const juce::StringArray&) override;
    void filesDropped(const juce::StringArray& files, int, int) override;

    std::function<void(const juce::File&)> onSampleFileDropped;

private:
    void drawRotatingVinylOverlay(juce::Graphics& g, juce::Rectangle<float> sceneRect) const;
    void drawMotionLines(juce::Graphics& g, juce::Rectangle<float> sceneRect, float bobOffset) const;

    const SharedTelemetry& telemetry;

    juce::Image imgBackdrop;
    juce::Image imgBodyHead;
    juce::Image imgDeckFg;
    juce::Image imgHandVinyl;
    juce::Image imgHandFader;

    float platterPos = 0.0f;
    float platterAngle = 0.0f;
    float platterVel = 0.0f;
    float faderVal = 0.5f;
    float bobPhase = 0.0f;
    float rmsEnergy = 0.0f;
    bool isDragHovered = false;
};

} // namespace sm4
