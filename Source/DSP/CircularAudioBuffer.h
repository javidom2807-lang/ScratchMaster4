#pragma once

#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>

namespace sm4
{

/**
 * Power-of-two stereo circular buffer with 4-point Hermite cubic interpolation
 * for artifact-free bidirectional varispeed scratching on live incoming audio.
 */
class CircularAudioBuffer
{
public:
    CircularAudioBuffer() = default;

    void prepare(double sampleRate, double maxSeconds = 4.0)
    {
        sr = std::max(8000.0, sampleRate);
        const size_t minSamples = static_cast<size_t>(std::ceil(sr * maxSeconds));
        size_t cap = 1024;
        while (cap < minSamples)
            cap <<= 1;

        bufferL.assign(cap, 0.0f);
        bufferR.assign(cap, 0.0f);
        mask = cap - 1;
        writePos = 0;
        resetFilters();
    }

    void clear() noexcept
    {
        std::fill(bufferL.begin(), bufferL.end(), 0.0f);
        std::fill(bufferR.begin(), bufferR.end(), 0.0f);
        writePos = 0;
        resetFilters();
    }

    void resetFilters() noexcept
    {
        lpStateL = lpStateR = 0.0f;
        dcX1L = dcY1L = dcX1R = dcY1R = 0.0f;
    }

    /** Push one stereo frame into the circular history buffer. */
    inline void push(float left, float right) noexcept
    {
        const size_t idx = writePos & mask;
        bufferL[idx] = left;
        bufferR[idx] = right;
        ++writePos;
    }

    /**
     * Read stereo sample at `delaySamples` behind write head using 4-point Hermite cubic interpolation.
     * Applies gentle anti-aliasing low-pass when |speed| > 1.35x and DC blocking.
     */
    void readHermite(double delaySamples, float speed, float& outL, float& outR) noexcept;

    size_t getCapacity() const noexcept { return mask + 1; }
    double getSampleRate() const noexcept { return sr; }

private:
    static inline float hermite4(float xm1, float x0, float x1, float x2, float frac) noexcept
    {
        const float c0 = x0;
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * frac + c2) * frac + c1) * frac + c0;
    }

    std::vector<float> bufferL;
    std::vector<float> bufferR;
    size_t mask = 0;
    size_t writePos = 0;
    double sr = 44100.0;

    // Gentle anti-alias + DC blocker states
    float lpStateL = 0.0f;
    float lpStateR = 0.0f;
    float dcX1L = 0.0f, dcY1L = 0.0f;
    float dcX1R = 0.0f, dcY1R = 0.0f;
};

} // namespace sm4
