#include "Humanizer.h"
#include <algorithm>
#include <cmath>

namespace sm4
{

double Humanizer::computeTimingOffsetMs(FastRandom& rng, float humanizeNorm) const noexcept
{
    const float h = std::clamp(humanizeNorm, 0.0f, 1.0f);
    if (h < 0.01f)
        return 0.0;

    // Magnitude strictly in [5, 18] ms range at full humanize, smoothly scaled down with knob
    const float minMs = 5.0f * h;
    const float maxMs = 5.0f + 13.0f * h;
    const float mag = rng.nextRange(minMs, maxMs);
    const float sign = rng.chance(0.5f) ? 1.0f : -1.0f;
    return static_cast<double>(sign * mag);
}

float Humanizer::computeAmplitudeScale(FastRandom& rng, float humanizeNorm, float baseMin, float baseMax) const noexcept
{
    const float h = std::clamp(humanizeNorm, 0.0f, 1.0f);
    const float spread = rng.nextRange(baseMin, baseMax);
    return 1.0f + (spread - 1.0f) * (0.35f + 0.65f * h);
}

float Humanizer::computeSpeedBias(FastRandom& rng, float humanizeNorm) const noexcept
{
    const float h = std::clamp(humanizeNorm, 0.0f, 1.0f);
    return 1.0f + rng.nextTriangular() * (0.04f + 0.14f * h);
}

CubicBezier1D Humanizer::humanizeBezier(const CubicBezier1D& base, FastRandom& rng, float humanizeNorm, float strength) const noexcept
{
    const float h = std::clamp(humanizeNorm, 0.0f, 1.0f);
    const float amp = strength * (0.25f + 0.75f * h);
    CubicBezier1D out = base;
    out.p1 = std::clamp(base.p1 + rng.nextTriangular() * amp, -1.25f, 1.25f);
    out.p2 = std::clamp(base.p2 + rng.nextTriangular() * amp, -1.25f, 1.25f);
    return out;
}

FaderSegment Humanizer::humanizeFaderSegment(const FaderSegment& base, FastRandom& rng, float humanizeNorm) const noexcept
{
    const float h = std::clamp(humanizeNorm, 0.0f, 1.0f);
    FaderSegment out = base;

    const float edgeShift = rng.nextTriangular() * 0.025f * h;
    out.openStart = std::clamp(base.openStart + edgeShift, 0.0f, 0.96f);
    out.openEnd = std::clamp(base.openEnd + rng.nextTriangular() * 0.025f * h, out.openStart + 0.03f, 1.0f);

    // Anti-click micro-fade stays strictly within 1.0 .. 3.0 ms with natural wrist asymmetry
    out.attackMs = std::clamp(base.attackMs + rng.nextTriangular() * 0.65f * h, 1.0f, 3.0f);
    out.releaseMs = std::clamp(base.releaseMs + rng.nextTriangular() * 0.75f * h, 1.0f, 3.0f);
    out.sharpnessBias = std::clamp(rng.nextTriangular() * 0.14f * h, -0.15f, 0.15f);
    return out;
}

} // namespace sm4
