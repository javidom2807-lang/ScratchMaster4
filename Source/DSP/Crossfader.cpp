#include "Crossfader.h"
#include <algorithm>
#include <cmath>

namespace sm4
{

void CrossfaderDSP::prepare(double sampleRate) noexcept
{
    sr = std::max(8000.0, sampleRate);
    reset();
}

void CrossfaderDSP::reset() noexcept
{
    linearState = 0.0f;
    shapedValue = 0.0f;
}

float CrossfaderDSP::process(float targetGate,
                             float sharpnessNorm,
                             float attackMs,
                             float releaseMs,
                             float sharpnessBias) noexcept
{
    const float clampedTarget = std::clamp(targetGate, 0.0f, 1.0f);
    const float effSharpness = std::clamp(sharpnessNorm + sharpnessBias, 0.0f, 1.0f);

    // Enforce authentic 1.0 to 3.0 ms anti-click micro-fade window
    const float edgeMs = (clampedTarget > linearState)
        ? std::clamp(attackMs, 1.0f, 3.0f)
        : std::clamp(releaseMs, 1.0f, 3.0f);

    // Slightly faster slew at high battle sharpness while preserving >= 1.0 ms anti-click
    const float adjustedMs = std::clamp(edgeMs * (1.20f - 0.35f * effSharpness), 1.0f, 3.0f);
    const float coeff = 1.0f - std::exp(-2.3f / (adjustedMs * 0.001f * static_cast<float>(sr)));

    linearState += coeff * (clampedTarget - linearState);
    if (std::abs(linearState) < 1.0e-5f)
        linearState = 0.0f;

    // Configurable battle-mixer cut curve (equal-power-ish blend -> steep ham-cut curve)
    const float power = 1.0f - 0.78f * effSharpness; // 1.0 linear/soft -> 0.22 fast steep snap
    const float curved = (linearState > 0.0f) ? std::pow(linearState, power) : 0.0f;

    // Subtle S-curve shoulder on very bottom/top removes hard derivative corners
    shapedValue = curved * curved * (3.0f - 2.0f * curved);
    return shapedValue;
}

} // namespace sm4
