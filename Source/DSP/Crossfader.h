#pragma once

namespace sm4
{

/**
 * Anti-click battle mixer crossfader DSP.
 * Uses a configurable sharp cut curve (Cut Sharpness) combined with a humanized
 * 1.0 to 3.0 ms micro-fade slew limiter to keep chirps & transforms razor-punchy
 * with zero digital clicks.
 */
class CrossfaderDSP
{
public:
    CrossfaderDSP() = default;

    void prepare(double sampleRate) noexcept;
    void reset() noexcept;

    /**
     * Step crossfader envelope one sample.
     * @param targetGate     0.0 (closed) .. 1.0 (open)
     * @param sharpnessNorm  0.0 (smooth DJ blend) .. 1.0 (razor battle mixer cut)
     * @param attackMs       per-cut humanized attack time in ms (clamped 1.0..3.0 ms)
     * @param releaseMs      per-cut humanized release time in ms (clamped 1.0..3.0 ms)
     * @param sharpnessBias  per-cut wrist inertia variation (-0.15..+0.15)
     * @return               smoothed gain value [0, 1]
     */
    float process(float targetGate,
                  float sharpnessNorm,
                  float attackMs,
                  float releaseMs,
                  float sharpnessBias) noexcept;

    float getCurrentValue() const noexcept { return shapedValue; }

private:
    double sr = 44100.0;
    float linearState = 0.0f;
    float shapedValue = 0.0f;
};

} // namespace sm4
