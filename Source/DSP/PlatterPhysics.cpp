#include "PlatterPhysics.h"
#include <cmath>
#include <algorithm>

namespace sm4
{

void PlatterPhysics::prepare(double sampleRate) noexcept
{
    sr = std::max(8000.0, sampleRate);
    reset();
}

void PlatterPhysics::reset() noexcept
{
    pos = 0.0f;
    vel = 0.0f;
    prevPos = 0.0f;
    speedEstimate = 0.0f;
    spinbackVel = -3.8f;
    wasSpinback = false;
}

void PlatterPhysics::step(float targetNormalizedPos,
                          float inertiaNorm,
                          float vinylSpeed,
                          bool isSpinback,
                          float& outPosition,
                          float& outVelocity,
                          float& outAngleRad) noexcept
{
    const float dt = static_cast<float>(1.0 / sr);
    const float clampedInertia = std::clamp(inertiaNorm, 0.0f, 1.0f);
    const float clampedSpeed = std::clamp(vinylSpeed, 0.5f, 1.8f);

    if (isSpinback)
    {
        if (!wasSpinback)
            spinbackVel = -3.4f * clampedSpeed; // fierce initial flick backwards

        // Exponential friction decay simulating free-spinning platter over slipmat
        const float decayHz = 1.6f + (1.0f - clampedInertia) * 2.2f;
        spinbackVel *= std::exp(-decayHz * dt);
        pos += spinbackVel * dt * 0.65f;
        vel = spinbackVel;
        wasSpinback = true;
    }
    else
    {
        wasSpinback = false;

        // 2nd-order spring-damper follower tuned to feel like real hand + slipmat
        // Low inertia -> snappy high natural frequency, tight damping
        // High inertia -> heavier momentum with gentle overshoot on fast chirps
        const float omega = (26.0f + (1.0f - clampedInertia) * 95.0f) * (0.75f + 0.35f * clampedSpeed);
        const float zeta = 0.72f + (1.0f - clampedInertia) * 0.32f;

        const float error = targetNormalizedPos - pos;
        const float accel = (omega * omega) * error - (2.0f * zeta * omega) * vel;

        vel += accel * dt;
        // Soft velocity limit prevents runaway at extreme sample rates / jumps
        vel = std::clamp(vel, -18.0f * clampedSpeed, 18.0f * clampedSpeed);
        pos += vel * dt;
        pos = std::clamp(pos, -1.6f, 1.6f);
    }

    // Approximate instantaneous playback speed ratio for audio interpolation & anti-alias
    const float deltaPos = pos - prevPos;
    prevPos = pos;
    const float rawSpeed = (deltaPos * static_cast<float>(sr)) * (0.35f * clampedSpeed);
    speedEstimate += 0.12f * (rawSpeed - speedEstimate);

    // Accumulate continuous visual turntable angle (33 1/3 RPM baseline = ~3.49 rad/s + scratch offset)
    constexpr float kTwoPi = 6.28318530718f;
    motorAngleRad += (3.4906585f * clampedSpeed + vel * 2.4f) * dt;
    if (motorAngleRad > kTwoPi) motorAngleRad -= kTwoPi;
    if (motorAngleRad < -kTwoPi) motorAngleRad += kTwoPi;

    outPosition = std::clamp(pos, -1.0f, 1.0f);
    outVelocity = speedEstimate;
    outAngleRad = motorAngleRad;
}

} // namespace sm4
