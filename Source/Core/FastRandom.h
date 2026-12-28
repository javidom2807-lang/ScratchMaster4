#pragma once

#include <cstdint>
#include <cmath>

namespace sm4
{

/** Lock-free, zero-allocation xoshiro128++ PRNG for audio & phrase threads. */
class FastRandom
{
public:
    explicit FastRandom(uint64_t seedValue = 0x5C4A7C4012345678ULL) noexcept
    {
        seed(seedValue);
    }

    void seed(uint64_t s) noexcept
    {
        s0 = splitMix32(s);
        s1 = splitMix32(s);
        s2 = splitMix32(s);
        s3 = splitMix32(s);
        if ((s0 | s1 | s2 | s3) == 0u)
            s0 = 0x9E3779B9u;
    }

    uint32_t nextUInt32() noexcept
    {
        const uint32_t result = rotl(s0 + s3, 7) + s0;
        const uint32_t t = s1 << 9;

        s2 ^= s0;
        s3 ^= s1;
        s1 ^= s2;
        s0 ^= s3;
        s2 ^= t;
        s3 = rotl(s3, 11);

        return result;
    }

    /** Uniform float in [0, 1). */
    float nextFloat() noexcept
    {
        return static_cast<float>(nextUInt32() >> 8) * (1.0f / 16777216.0f);
    }

    /** Uniform float in [minVal, maxVal]. */
    float nextRange(float minVal, float maxVal) noexcept
    {
        return minVal + (maxVal - minVal) * nextFloat();
    }

    /** Uniform float in [-1, 1]. */
    float nextBipolar() noexcept
    {
        return nextFloat() * 2.0f - 1.0f;
    }

    /** Soft bell-curved pseudo-normal value in approx [-1, 1] (no trig, RT-safe). */
    float nextTriangular() noexcept
    {
        return (nextFloat() + nextFloat() + nextFloat()) * (2.0f / 3.0f) - 1.0f;
    }

    /** Uniform int in [minVal, maxVal] inclusive. */
    int nextInt(int minVal, int maxVal) noexcept
    {
        if (maxVal <= minVal)
            return minVal;
        const uint32_t span = static_cast<uint32_t>(maxVal - minVal + 1);
        return minVal + static_cast<int>(nextUInt32() % span);
    }

    bool chance(float probability) noexcept
    {
        return nextFloat() < probability;
    }

private:
    static uint32_t rotl(uint32_t x, int k) noexcept
    {
        return (x << k) | (x >> (32 - k));
    }

    static uint32_t splitMix32(uint64_t& x) noexcept
    {
        x += 0x9E3779B97F4A7C15ULL;
        uint64_t z = x;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return static_cast<uint32_t>(z ^ (z >> 31));
    }

    uint32_t s0 = 0x12345678u;
    uint32_t s1 = 0x9E3779B9u;
    uint32_t s2 = 0x7F4A7C15u;
    uint32_t s3 = 0xDEADBEEFu;
};

} // namespace sm4
