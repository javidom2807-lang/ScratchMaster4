#pragma once

#include <JuceHeader.h>
#include "../Core/ScratchTypes.h"
#include "../Core/SharedTelemetry.h"
#include "../Core/PhraseDoubleBuffer.h"
#include <array>

namespace sm4
{

/**
 * Real-time oscilloscope displaying:
 * - Solid glowing cyan curve: live platter position history
 * - Solid glowing purple curve: live crossfader cut envelope
 * - Dashed cyan/purple curves: upcoming planned Bezier phrase preview
 * - Bottom bar: CURRENT TECHNIQUE live transition + mini X-fader graphic
 */
class ScratchVisualizer : public juce::Component
{
public:
    ScratchVisualizer(const SharedTelemetry& telemetryRef, const PhraseDoubleBuffer& phrasesRef);

    void paint(juce::Graphics& g) override;

    /** Called by editor 60 fps timer to copy lock-free ring snapshot & repaint. */
    void updateSnapshot();

private:
    const SharedTelemetry& telemetry;
    const PhraseDoubleBuffer& phrases;

    std::array<float, 128> livePlatter {};
    std::array<float, 128> liveFader {};
    ScratchTechnique currentTech = ScratchTechnique::Flare2Click;
    ScratchTechnique nextTech = ScratchTechnique::Chirp;
    float phraseProgress = 0.0f;
    float faderValue = 0.5f;
};

} // namespace sm4
