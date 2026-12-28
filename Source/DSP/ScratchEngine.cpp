#include "ScratchEngine.h"
#include <cmath>
#include <algorithm>

namespace sm4
{

ScratchEngine::ScratchEngine(PhraseDoubleBuffer& phrases,
                             SharedTelemetry& sharedTelemetry,
                             SamplePlayer& sample) noexcept
    : phraseBuffer(phrases)
    , telemetry(sharedTelemetry)
    , samplePlayer(sample)
{
}

void ScratchEngine::prepare(double sampleRate, int /*maxBlockSize*/)
{
    sr = std::max(8000.0, sampleRate);
    circularBuffer.prepare(sr, 4.0);
    samplePlayer.prepare(sr);
    platterPhysics.prepare(sr);
    crossfaderDsp.prepare(sr);
    scopeDecimInterval = std::max(64, static_cast<int>(sr / 120.0));
    reset();
}

void ScratchEngine::reset() noexcept
{
    circularBuffer.clear();
    platterPhysics.reset();
    crossfaderDsp.reset();
    internalBeatPos = 0.0;
    lastPhraseCycle = -1.0;
    scopeDecimCounter = 0;
    rmsAccum = 0.0f;
    rmsCount = 0;
    smoothedRms = 0.0f;
}

void ScratchEngine::process(juce::AudioBuffer<float>& buffer,
                            const EngineParams& params,
                            double hostBpm,
                            double hostPpq,
                            bool hasPpq,
                            bool hostIsPlaying) noexcept
{
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
        return;

    const double bpm = std::clamp(hostBpm, 50.0, 220.0);
    const double beatsPerSample = (bpm / 60.0) / sr;

    // Detect transport Play rising edge -> swap fresh phrase if not frozen
    if (hostIsPlaying && !wasHostPlaying && !params.freeze)
    {
        if (!phraseBuffer.trySwapOnAudioThread(true))
            phraseBuffer.signalNeedNextPhrase();
    }
    wasHostPlaying = hostIsPlaying;

    // Sync beat clock to AudioPlayHead PPQ when available & playing, else free-run smoothly
    if (hostIsPlaying && hasPpq)
        internalBeatPos = std::max(0.0, hostPpq);

    // Check for any immediate manual Re-roll swap
    phraseBuffer.trySwapOnAudioThread(false);

    float* leftPtr = buffer.getWritePointer(0);
    float* rightPtr = numChannels > 1 ? buffer.getWritePointer(1) : nullptr;

    const bool useSample = (params.sourceMode == InputSourceMode::LoadedSample) && samplePlayer.hasSample();

    // Base live scratch window in seconds so forward/back throws stay clean behind write pointer
    const double throwSeconds = 0.24 * static_cast<double>(std::clamp(params.vinylSpeed, 0.5f, 1.8f));
    const double centerDelaySamples = std::max(sr * (throwSeconds + 0.06), 1024.0);
    const double throwSamples = sr * throwSeconds;

    ScratchTechnique activeTech = ScratchTechnique::Rest;
    ScratchTechnique nextTech = ScratchTechnique::Rest;
    float lastPlatPos = 0.0f;
    float lastPlatVel = 0.0f;
    float lastPlatAngle = 0.0f;
    float lastFader = 0.0f;
    double lastPhraseProgress = 0.0;

    // Keep internal clock advancing gently even when stopped so DJ stays alive for live auditioning
    const double effectiveBeatsPerSample = hostIsPlaying ? beatsPerSample : beatsPerSample;

    for (int i = 0; i < numSamples; ++i)
    {
        const float inL = leftPtr[i];
        const float inR = rightPtr != nullptr ? rightPtr[i] : inL;

        // Always feed incoming live audio into circular history buffer
        circularBuffer.push(inL, inR);

        const PhraseData& phrase = phraseBuffer.getActivePhrase();
        const double totalBeats = std::max(1.0, phrase.totalBeats);
        const double cycleIndex = std::floor(internalBeatPos / totalBeats);
        const double beatInPhrase = std::fmod(internalBeatPos, totalBeats);
        const double normProgress = beatInPhrase / totalBeats;

        // Swap smoothly at phrase boundary when Freeze is disabled
        if (cycleIndex != lastPhraseCycle)
        {
            if (lastPhraseCycle >= 0.0 && !params.freeze)
            {
                phraseBuffer.trySwapOnAudioThread(true);
                if (!phraseBuffer.hasPendingPhrase())
                    phraseBuffer.signalNeedNextPhrase();
            }
            lastPhraseCycle = cycleIndex;
        }

        // Pre-warm next phrase into idle slot halfway through current phrase
        if (!params.freeze && normProgress > 0.55 && !phraseBuffer.hasPendingPhrase())
            phraseBuffer.signalNeedNextPhrase();

        // Lookup active ScratchEvent inside the immutable phrase snapshot
        float targetPlatter = 0.0f;
        float targetFader = 0.0f;
        float attackMs = 1.8f;
        float releaseMs = 1.8f;
        float sharpnessBias = 0.0f;
        bool isSpinback = false;

        for (uint16_t e = 0; e < phrase.numEvents; ++e)
        {
            const auto& ev = phrase.events[e];
            if (beatInPhrase >= ev.startBeat && beatInPhrase <= ev.startBeat + ev.durationBeats)
            {
                const float u = static_cast<float>(
                    (beatInPhrase - ev.startBeat) / std::max(0.001, ev.durationBeats));
                targetPlatter = ev.evaluatePlatterOffset(u);
                targetFader = ev.evaluateFaderTarget(u, attackMs, releaseMs, sharpnessBias);
                isSpinback = ev.isSpinback > 0.5f;
                activeTech = ev.technique;
                nextTech = ev.nextTechnique;
                break;
            }
        }

        // Scale scratch throw depth smoothly with Intensity (0% = clean bypass / idle)
        targetPlatter *= (0.20f + 0.80f * params.intensityNorm);

        // Physics follower (motor torque + slipmat inertia)
        float platPos = 0.0f;
        float platVel = 0.0f;
        float platAngle = 0.0f;
        platterPhysics.step(targetPlatter,
                            params.inertiaNorm,
                            params.vinylSpeed,
                            isSpinback,
                            platPos,
                            platVel,
                            platAngle);

        // Crossfader curve + 1..3 ms anti-click micro-fade slew limiter
        const float faderInput = params.manualFader ? params.manualFaderValue : targetFader;
        const float faderGain = crossfaderDsp.process(faderInput,
                                                      params.cutSharpnessNorm,
                                                      attackMs,
                                                      releaseMs,
                                                      sharpnessBias);

        // Read scratched audio via 4-point Hermite cubic interpolation
        float wetL = 0.0f;
        float wetR = 0.0f;
        if (useSample)
        {
            const double sampleOffset = (beatInPhrase * 0.06) + static_cast<double>(platPos) * throwSeconds;
            samplePlayer.readAtOffsetSeconds(sampleOffset, platVel, wetL, wetR);
        }
        else
        {
            const double delaySamples = centerDelaySamples - static_cast<double>(platPos) * throwSamples;
            circularBuffer.readHermite(delaySamples, platVel, wetL, wetR);
        }

        wetL *= faderGain;
        wetR *= faderGain;

        // Smooth bypass at low intensity so user can blend live groove seamlessly
        const float scratchMix = std::clamp(params.intensityNorm * 1.4f, 0.0f, 1.0f);
        const float dryL = useSample ? 0.0f : inL;
        const float dryR = useSample ? 0.0f : inR;

        const float outL = std::clamp(dryL * (1.0f - scratchMix) + wetL * scratchMix, -1.5f, 1.5f);
        const float outR = std::clamp(dryR * (1.0f - scratchMix) + wetR * scratchMix, -1.5f, 1.5f);

        leftPtr[i] = outL;
        if (rightPtr != nullptr)
            rightPtr[i] = outR;

        // RMS metering accumulator
        rmsAccum += 0.5f * (outL * outL + outR * outR);
        ++rmsCount;

        // Decimated scope ring buffer push (~120 Hz)
        if (++scopeDecimCounter >= scopeDecimInterval)
        {
            scopeDecimCounter = 0;
            telemetry.pushScopeSample(platPos, faderGain);
        }

        lastPlatPos = platPos;
        lastPlatVel = platVel;
        lastPlatAngle = platAngle;
        lastFader = faderGain;
        lastPhraseProgress = normProgress;

        internalBeatPos += effectiveBeatsPerSample;
    }

    // Smooth RMS energy for LED meters & subtle reactive DJ bounce
    if (rmsCount > 0)
    {
        const float blockRms = std::sqrt(rmsAccum / static_cast<float>(rmsCount));
        smoothedRms += 0.35f * (std::clamp(blockRms * 2.4f, 0.0f, 1.0f) - smoothedRms);
        rmsAccum = 0.0f;
        rmsCount = 0;
    }

    // Publish scalar lock-free telemetry (memory_order_relaxed)
    telemetry.platterPosition.store(lastPlatPos, std::memory_order_relaxed);
    telemetry.platterVelocity.store(lastPlatVel, std::memory_order_relaxed);
    telemetry.platterAngleRad.store(lastPlatAngle, std::memory_order_relaxed);
    telemetry.crossfaderValue.store(lastFader, std::memory_order_relaxed);
    telemetry.headBobPhase.store(static_cast<float>(std::fmod(internalBeatPos, 1.0)), std::memory_order_relaxed);
    telemetry.audioRmsLevel.store(smoothedRms, std::memory_order_relaxed);
    telemetry.currentTechniqueId.store(static_cast<uint8_t>(activeTech), std::memory_order_relaxed);
    telemetry.nextTechniqueId.store(static_cast<uint8_t>(nextTech), std::memory_order_relaxed);
    telemetry.phraseProgress.store(static_cast<float>(lastPhraseProgress), std::memory_order_relaxed);
    telemetry.currentBpm.store(static_cast<float>(bpm), std::memory_order_relaxed);
    telemetry.isHostPlaying.store(hostIsPlaying, std::memory_order_relaxed);
    telemetry.isFrozen.store(params.freeze, std::memory_order_relaxed);
    telemetry.sampleLoaded.store(samplePlayer.hasSample(), std::memory_order_relaxed);
    telemetry.activeStyleId.store(static_cast<uint8_t>(params.style), std::memory_order_relaxed);
}

} // namespace sm4
