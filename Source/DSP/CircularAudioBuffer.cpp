#include "CircularAudioBuffer.h"

namespace sm4
{

void CircularAudioBuffer::readHermite(double delaySamples, float speed, float& outL, float& outR) noexcept
{
    if (mask == 0)
    {
        outL = 0.0f;
        outR = 0.0f;
        return;
    }

    const double maxDelay = static_cast<double>(mask) - 8.0;
    const double clampedDelay = std::clamp(delaySamples, 2.0, maxDelay);

    const double readPosD = static_cast<double>(writePos) - clampedDelay;
    const int64_t idxFloor = static_cast<int64_t>(std::floor(readPosD));
    const float frac = static_cast<float>(readPosD - static_cast<double>(idxFloor));

    const size_t i0 = static_cast<size_t>(idxFloor) & mask;
    const size_t im1 = (i0 - 1u) & mask;
    const size_t i1 = (i0 + 1u) & mask;
    const size_t i2 = (i0 + 2u) & mask;

    float l = hermite4(bufferL[im1], bufferL[i0], bufferL[i1], bufferL[i2], frac);
    float r = hermite4(bufferR[im1], bufferR[i0], bufferR[i1], bufferR[i2], frac);

    // Adaptive mild one-pole anti-aliasing when pitched high during fast chirps/flares/spinbacks
    const float absSpeed = std::abs(speed);
    if (absSpeed > 1.35f)
    {
        const float cutoffNorm = std::clamp(0.45f / absSpeed, 0.08f, 0.45f);
        const float alpha = 1.0f - std::exp(-6.28318530718f * cutoffNorm);
        lpStateL += alpha * (l - lpStateL);
        lpStateR += alpha * (r - lpStateR);
        l = lpStateL;
        r = lpStateR;
    }
    else
    {
        lpStateL = l;
        lpStateR = r;
    }

    // DC blocker prevents sub-sonic thumps on fast reverse reversals
    constexpr float kDcR = 0.995f;
    const float yl = l - dcX1L + kDcR * dcY1L;
    dcX1L = l;
    dcY1L = yl;

    const float yr = r - dcX1R + kDcR * dcY1R;
    dcX1R = r;
    dcY1R = yr;

    outL = yl;
    outR = yr;
}

} // namespace sm4
