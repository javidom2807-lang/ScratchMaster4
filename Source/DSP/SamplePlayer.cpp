#include "SamplePlayer.h"
#include <cmath>
#include <algorithm>

namespace sm4
{

SamplePlayer::SamplePlayer()
{
    formatManager.registerBasicFormats();
}

SamplePlayer::~SamplePlayer()
{
    activeSample.store(nullptr, std::memory_order_release);
    ownedSamples.clear();
}

void SamplePlayer::prepare(double hostSampleRate) noexcept
{
    hostSr = std::max(8000.0, hostSampleRate);
    lpStateL = lpStateR = 0.0f;
}

bool SamplePlayer::loadFromFile(const juce::File& file)
{
    if (!file.existsAsFile())
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 4)
        return false;

    // Limit maximum sample length to 30 seconds to keep memory usage reasonable
    const int64_t maxLen = static_cast<int64_t>(reader->sampleRate * 30.0);
    const int numToRead = static_cast<int>(std::min<int64_t>(reader->lengthInSamples, maxLen));

    auto newData = std::make_unique<SampleData>();
    newData->sampleRate = reader->sampleRate > 0.0 ? reader->sampleRate : hostSr;
    newData->numSamples = numToRead;
    newData->left.resize(static_cast<size_t>(numToRead));
    newData->right.resize(static_cast<size_t>(numToRead));

    juce::AudioBuffer<float> temp(std::min(2, static_cast<int>(reader->numChannels)), numToRead);
    reader->read(&temp, 0, numToRead, 0, true, reader->numChannels > 1);

    std::copy_n(temp.getReadPointer(0), numToRead, newData->left.data());
    if (temp.getNumChannels() > 1)
        std::copy_n(temp.getReadPointer(1), numToRead, newData->right.data());
    else
        std::copy_n(temp.getReadPointer(0), numToRead, newData->right.data());

    const SampleData* rawPtr = newData.get();
    ownedSamples.push_back(std::move(newData));
    activeSample.store(rawPtr, std::memory_order_release);
    loadedName = file.getFileNameWithoutExtension();
    return true;
}

void SamplePlayer::garbageCollectRetired()
{
    const SampleData* current = activeSample.load(std::memory_order_acquire);
    if (ownedSamples.size() <= 2)
        return;

    // Keep the currently active buffer and most recent previous buffer for RT safety
    auto it = ownedSamples.begin();
    while (it != ownedSamples.end() && ownedSamples.size() > 2)
    {
        if (it->get() != current)
            it = ownedSamples.erase(it);
        else
            ++it;
    }
}

void SamplePlayer::readAtOffsetSeconds(double offsetSeconds, float speed, float& outL, float& outR) noexcept
{
    const SampleData* data = activeSample.load(std::memory_order_acquire);
    if (data == nullptr || data->numSamples < 4)
    {
        outL = 0.0f;
        outR = 0.0f;
        return;
    }

    const double len = static_cast<double>(data->numSamples);
    double pos = cuePositionSamples + offsetSeconds * data->sampleRate;
    pos = std::fmod(pos, len);
    if (pos < 0.0)
        pos += len;

    const int i0 = static_cast<int>(std::floor(pos));
    const float frac = static_cast<float>(pos - static_cast<double>(i0));
    const int n = data->numSamples;

    const auto wrap = [n](int idx) noexcept -> size_t {
        int r = idx % n;
        if (r < 0) r += n;
        return static_cast<size_t>(r);
    };

    const size_t im1 = wrap(i0 - 1);
    const size_t iz0 = wrap(i0);
    const size_t ip1 = wrap(i0 + 1);
    const size_t ip2 = wrap(i0 + 2);

    float l = hermite4(data->left[im1], data->left[iz0], data->left[ip1], data->left[ip2], frac);
    float r = hermite4(data->right[im1], data->right[iz0], data->right[ip1], data->right[ip2], frac);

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

    outL = l;
    outR = r;
}

} // namespace sm4
