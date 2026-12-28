#pragma once

#include "../Core/ScratchTypes.h"

namespace sm4
{

/**
 * Physical turntable + slipmat inertia model.
 * Smooths Bezier platter target positions via a 2nd-order spring-damper follower
 * so every scratch exhibits realistic motor torque, hand friction, and slipmat glide.
 */
class PlatterPhysics
{
public:
    PlatterPhysics() = default;

    void prepare(double sampleRate) noexcept;
    void reset() noexcept;

    /**
     * Step physics one audio sample toward `targetNormalizedPos` [-1, +1].
     * @param inertiaNorm   0 (tight direct-drive grip) .. 1 (loose slipmat float/overshoot)
     * @param vinylSpeed    0.5 .. 1.8 multiplier controlling scratch throw speed/width
     * @param isSpinback    true enables free exponential spinback deceleration
     */
    void step(float targetNormalizedPos,
              float inertiaNorm,
              float vinylSpeed,
              bool isSpinback,
              float& outPosition,
              float& outVelocity,
              float& outAngleRad) noexcept;

private:
    double sr = 44100.0;
    float pos = 0.0f;
    float vel = 0.0f;
    float motorAngleRad = 0.0f;
    float prevPos = 0.0f;
    float speedEstimate = 0.0f;
    float spinbackVel = -3.8f;
    bool wasSpinback = false;
};

} // namespace sm4
