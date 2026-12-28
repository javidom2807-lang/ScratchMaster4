#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <memory>
#include <vector>

namespace sm4
{

struct SampleData
{
    std::vector<float> left;
    std::vector<float> right;
    double sampleRate = 44100.0;
    int numSamples = 0;
};

/**
 * Lock-free loaded sample player supporting WAV/AIFF/FLAC.
 * Decodes files strictly on the message thread and swaps an immutable raw pointer
 * onto the audio thread (retired buffers are freed safely on the message thread).
 */
class SamplePlayer
{
public:
    SamplePlayer();
    ~SamplePlayer();

    void prepare(double hostSampleRate) noexcept;

    /** Call from message thread only (never inside processBlock). */
    bool loadFromFile(const juce::File& file);

    /** Call periodically from message thread to reclaim old replaced SampleData buffers. */
    void garbageCollectRetired();

    bool hasSample() const noexcept
    {
        return activeSample.load(std::memory_order_acquire) != nullptr;
    }

    juce::String getLoadedFileName() const
    {
        return loadedName;
    }

    /** Reset cue position (audio thread). */
    void resetCue() noexcept
    {
        cuePositionSamples = 0.0;
    }

    /**
     * Read stereo sample at an offset in seconds from the cue point using 4-point Hermite interpolation.
     * Wraps smoothly for continuous scratching on vocal stabs or drum breaks.
     */
    void readAtOffsetSeconds(double offsetSeconds, float speed, float& outL, float& outR) noexcept;

private:
    static inline float hermite4(float xm1, float x0, float x1, float x2, float frac) noexcept
    {
        const float c0 = x0;
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * frac + c2) * frac + c1) * frac + c0;
    }

    juce::AudioFormatManager formatManager;
    std::atomic<const SampleData*> activeSample { nullptr };
    std::vector<std::unique_ptr<SampleData>> ownedSamples; // message-thread ownership pool
    juce::String loadedName;

    double hostSr = 44100.0;
    double cuePositionSamples = 0.0;
    float lpStateL = 0.0f;
    float lpStateR = 0.0f;
};

} // namespace sm4
