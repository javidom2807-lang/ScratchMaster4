#pragma once

#include "ScratchTypes.h"
#include <array>
#include <atomic>
#include <cstdint>

namespace sm4
{

/**
 * Lock-free audio-to-GUI telemetry bridge.
 * All writes from processBlock use memory_order_relaxed (no mutex, no allocation).
 * GUI reads at ~60 fps inside juce::Timer.
 */
struct SharedTelemetry
{
    // Real-time DJ & deck kinematics
    std::atomic<float> platterPosition { 0.0f };     // normalized vinyl displacement [-1, +1]
    std::atomic<float> platterAngleRad { 0.0f };     // cumulative vinyl rotation + scratch angle
    std::atomic<float> platterVelocity { 0.0f };     // signed playback speed multiplier
    std::atomic<float> crossfaderValue { 0.0f };     // post-slew fader gain [0, 1]
    std::atomic<float> headBobPhase { 0.0f };        // beat phase [0, 1) synced to BPM
    std::atomic<float> audioRmsLevel { 0.0f };       // output energy [0, 1] for LEDs & motion glow

    // Live phrase / technique readout
    std::atomic<uint8_t> currentTechniqueId { static_cast<uint8_t>(ScratchTechnique::BabyScratch) };
    std::atomic<uint8_t> nextTechniqueId { static_cast<uint8_t>(ScratchTechnique::Chirp) };
    std::atomic<float> phraseProgress { 0.0f };      // [0, 1) inside current phrase
    std::atomic<float> currentBpm { 92.0f };
    std::atomic<bool> isHostPlaying { false };
    std::atomic<bool> isFrozen { false };
    std::atomic<bool> sampleLoaded { false };
    std::atomic<uint8_t> activeStyleId { static_cast<uint8_t>(ScratchStyle::BattleAgg) };

    // Lock-free visual scope ring buffer (fixed size, overwritten continuously)
    static constexpr uint32_t kScopeSize = 256;
    static constexpr uint32_t kScopeMask = kScopeSize - 1;
    std::array<std::atomic<float>, kScopeSize> scopePlatter {};
    std::array<std::atomic<float>, kScopeSize> scopeFader {};
    std::atomic<uint32_t> scopeWriteIndex { 0 };

    void pushScopeSample(float plat, float fader) noexcept
    {
        const uint32_t idx = scopeWriteIndex.load(std::memory_order_relaxed);
        const uint32_t slot = idx & kScopeMask;
        scopePlatter[slot].store(plat, std::memory_order_relaxed);
        scopeFader[slot].store(fader, std::memory_order_relaxed);
        scopeWriteIndex.store(idx + 1u, std::memory_order_relaxed);
    }

    SharedTelemetry() noexcept
    {
        for (uint32_t i = 0; i < kScopeSize; ++i)
        {
            scopePlatter[i].store(0.0f, std::memory_order_relaxed);
            scopeFader[i].store(0.0f, std::memory_order_relaxed);
        }
    }
};

} // namespace sm4
