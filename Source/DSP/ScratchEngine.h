#pragma once

#include <JuceHeader.h>
#include "../Core/PhraseDoubleBuffer.h"
#include "../Core/SharedTelemetry.h"
#include "CircularAudioBuffer.h"
#include "SamplePlayer.h"
#include "PlatterPhysics.h"
#include "Crossfader.h"

namespace sm4
{

struct EngineParams
{
    float intensityNorm = 0.75f;     // 0..1
    float humanizeNorm = 0.82f;      // 0..1
    float cutSharpnessNorm = 0.65f;  // 0..1
    float vinylSpeed = 1.0f;         // 0.5..1.8
    float inertiaNorm = 0.48f;       // 0..1
    bool freeze = false;
    bool manualFader = false;
    float manualFaderValue = 0.5f;
    InputSourceMode sourceMode = InputSourceMode::LiveInput;
    ScratchStyle style = ScratchStyle::BattleAgg;
};

/**
 * Lock-free real-time DSP orchestrator called from AudioProcessor::processBlock.
 * Zero heap allocations, zero mutexes, zero string handling.
 */
class ScratchEngine
{
public:
    ScratchEngine(PhraseDoubleBuffer& phrases, SharedTelemetry& telemetry, SamplePlayer& samplePlayer) noexcept;

    void prepare(double sampleRate, int maxBlockSize);
    void reset() noexcept;

    void process(juce::AudioBuffer<float>& buffer,
                 const EngineParams& params,
                 double hostBpm,
                 double hostPpq,
                 bool hasPpq,
                 bool hostIsPlaying) noexcept;

private:
    PhraseDoubleBuffer& phraseBuffer;
    SharedTelemetry& telemetry;
    SamplePlayer& samplePlayer;

    CircularAudioBuffer circularBuffer;
    PlatterPhysics platterPhysics;
    CrossfaderDSP crossfaderDsp;

    double sr = 44100.0;
    double internalBeatPos = 0.0;
    double lastPhraseCycle = -1.0;
    bool wasHostPlaying = false;

    // Telemetry decimation (~120 Hz)
    int scopeDecimCounter = 0;
    int scopeDecimInterval = 368;
    float rmsAccum = 0.0f;
    int rmsCount = 0;
    float smoothedRms = 0.0f;
};

} // namespace sm4
