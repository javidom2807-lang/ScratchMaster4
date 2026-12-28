#pragma once

#include "../Core/FastRandom.h"
#include "../Core/ScratchTypes.h"

namespace sm4
{

/**
 * Applies human micro-imperfections so no two scratches ever sound robotic or identical:
 * - Timing deviation: ±5 ms to ±18 ms relative to DAW grid (scaled by Humanize)
 * - Gesture amplitude/throw distance and speed variations
 * - Bezier control-point perturbation (never identical curves back-to-back)
 * - Crossfader edge inertia variation (1.0 to 3.0 ms micro-fades + cut timing shift)
 */
class Humanizer
{
public:
    Humanizer() = default;

    /** Offset startBeat by ±5..±18 ms scaled by humanizeNorm (0..1). */
    double computeTimingOffsetMs(FastRandom& rng, float humanizeNorm) const noexcept;

    /** Vary vinyl throw amplitude so consecutive gestures never travel identical distance. */
    float computeAmplitudeScale(FastRandom& rng, float humanizeNorm, float baseMin = 0.78f, float baseMax = 1.18f) const noexcept;

    /** Slight motor/wrist speed variation. */
    float computeSpeedBias(FastRandom& rng, float humanizeNorm) const noexcept;

    /** Perturb interior Bezier control points organically without flipping endpoints. */
    CubicBezier1D humanizeBezier(const CubicBezier1D& base, FastRandom& rng, float humanizeNorm, float strength = 0.14f) const noexcept;

    /** Add natural wrist inertia jitter to a crossfader open/close segment. */
    FaderSegment humanizeFaderSegment(const FaderSegment& base, FastRandom& rng, float humanizeNorm) const noexcept;
};

} // namespace sm4
