#pragma once

#include <array>
#include <cstdint>
#include <cmath>
#include <algorithm>

namespace sm4
{

enum class ScratchTechnique : uint8_t
{
    Rest = 0,
    BabyScratch,
    Chirp,
    Transform,
    Forward,
    StutterRelease,
    Flare1Click,
    Flare2Click,
    Drag,
    Spinback,
    Count
};

inline constexpr int kNumTechniques = static_cast<int>(ScratchTechnique::Count);

enum class ScratchStyle : uint8_t
{
    BoomBap = 0,
    RapGroove,
    BattleAgg,
    StreetCuts,
    Count
};

inline constexpr int kNumStyles = static_cast<int>(ScratchStyle::Count);

enum class InputSourceMode : uint8_t
{
    LiveInput = 0,
    LoadedSample = 1
};

inline const char* getTechniqueShortName(ScratchTechnique tech) noexcept
{
    switch (tech)
    {
        case ScratchTechnique::Rest:           return "BREATH";
        case ScratchTechnique::BabyScratch:    return "BABY SCRATCH";
        case ScratchTechnique::Chirp:          return "CHIRP";
        case ScratchTechnique::Transform:      return "TRANSFORM";
        case ScratchTechnique::Forward:        return "FORWARD";
        case ScratchTechnique::StutterRelease: return "STUTTER / REL";
        case ScratchTechnique::Flare1Click:    return "1-CLICK FLARE";
        case ScratchTechnique::Flare2Click:    return "2-CLICK FLARE";
        case ScratchTechnique::Drag:           return "DRAG";
        case ScratchTechnique::Spinback:       return "SPINBACK";
        default:                               return "LIVE CUT";
    }
}

inline const char* getStyleName(ScratchStyle style) noexcept
{
    switch (style)
    {
        case ScratchStyle::BoomBap:    return "BOOM BAP";
        case ScratchStyle::RapGroove:  return "RAP GROOVE";
        case ScratchStyle::BattleAgg:  return "BATTLE AGG.";
        case ScratchStyle::StreetCuts: return "STREET CUTS";
        default:                       return "BOOM BAP";
    }
}

/** 1D Cubic Bezier curve evaluated over normalized time u in [0, 1]. */
struct CubicBezier1D
{
    float p0 = 0.0f;
    float p1 = 0.0f;
    float p2 = 0.0f;
    float p3 = 0.0f;

    float evaluate(float u) const noexcept
    {
        const float t = std::clamp(u, 0.0f, 1.0f);
        const float inv = 1.0f - t;
        const float inv2 = inv * inv;
        const float t2 = t * t;
        return (inv2 * inv * p0)
             + (3.0f * inv2 * t * p1)
             + (3.0f * inv * t2 * p2)
             + (t2 * t * p3);
    }

    /** Derivative dB/du for velocity feed-forward. */
    float derivative(float u) const noexcept
    {
        const float t = std::clamp(u, 0.0f, 1.0f);
        const float inv = 1.0f - t;
        return 3.0f * inv * inv * (p1 - p0)
             + 6.0f * inv * t * (p2 - p1)
             + 3.0f * t * t * (p3 - p2);
    }
};

/** One crossfader open/close gate segment inside a ScratchEvent (normalized [0, 1]). */
struct FaderSegment
{
    float openStart = 0.0f;
    float openEnd = 1.0f;
    float targetLevel = 1.0f;
    float attackMs = 1.6f;     // humanized micro-fade 1..3 ms
    float releaseMs = 1.8f;    // humanized micro-fade 1..3 ms
    float sharpnessBias = 0.0f; // per-cut hand inertia variation (-0.15..+0.15)
};

inline constexpr int kMaxSubCurves = 4;
inline constexpr int kMaxFaderSegments = 8;
inline constexpr int kMaxEventsPerPhrase = 64;

/** Single musical scratch gesture (zero heap allocations). */
struct ScratchEvent
{
    ScratchTechnique technique = ScratchTechnique::Rest;
    ScratchTechnique nextTechnique = ScratchTechnique::Rest;

    double startBeat = 0.0;         // quantized start + humanized ms offset converted to beats
    double durationBeats = 0.5;
    double timingOffsetMs = 0.0;    // ±5 to ±18 ms human timing offset applied

    // Up to 4 chained Bezier segments for complex gestures (push/pull/stutter/spinback)
    uint8_t numMotionCurves = 1;
    std::array<float, kMaxSubCurves> curveSplitU { 1.0f, 1.0f, 1.0f, 1.0f };
    std::array<CubicBezier1D, kMaxSubCurves> motionCurves {};

    // Crossfader cut envelope segments
    uint8_t numFaderSegments = 0;
    std::array<FaderSegment, kMaxFaderSegments> faderSegments {};

    // Physical modifiers
    float amplitudeScale = 1.0f;    // humanized vinyl throw distance
    float speedBias = 1.0f;         // slight motor/hand speed variation
    float isSpinback = 0.0f;        // > 0.5 enables free exponential spinback decay

    float evaluatePlatterOffset(float u) const noexcept
    {
        if (numMotionCurves == 0)
            return 0.0f;

        const float clamped = std::clamp(u, 0.0f, 1.0f);
        float prevSplit = 0.0f;
        for (uint8_t i = 0; i < numMotionCurves; ++i)
        {
            const float endSplit = (i + 1 == numMotionCurves) ? 1.0f : curveSplitU[i];
            if (clamped <= endSplit || i + 1 == numMotionCurves)
            {
                const float span = std::max(0.0001f, endSplit - prevSplit);
                const float localU = (clamped - prevSplit) / span;
                return motionCurves[i].evaluate(localU) * amplitudeScale;
            }
            prevSplit = endSplit;
        }
        return motionCurves[numMotionCurves - 1].evaluate(1.0f) * amplitudeScale;
    }

    float evaluateFaderTarget(float u, float& outAttackMs, float& outReleaseMs, float& outBias) const noexcept
    {
        outAttackMs = 1.8f;
        outReleaseMs = 1.8f;
        outBias = 0.0f;

        for (uint8_t i = 0; i < numFaderSegments; ++i)
        {
            const auto& seg = faderSegments[i];
            if (u >= seg.openStart && u <= seg.openEnd)
            {
                outAttackMs = seg.attackMs;
                outReleaseMs = seg.releaseMs;
                outBias = seg.sharpnessBias;
                return seg.targetLevel;
            }
        }
        return 0.0f;
    }
};

/** Immutable fixed-size phrase snapshot passed lock-free from generator to audio thread. */
struct PhraseData
{
    uint32_t epoch = 0;
    int numBars = 2;
    double totalBeats = 8.0;
    ScratchStyle style = ScratchStyle::BoomBap;
    uint16_t numEvents = 0;
    std::array<ScratchEvent, kMaxEventsPerPhrase> events {};

    // Pre-sampled trajectory preview for dashed upcoming curve in GUI (lock-free read)
    static constexpr int kPreviewPoints = 128;
    std::array<float, kPreviewPoints> previewPlatter {};
    std::array<float, kPreviewPoints> previewFader {};

    void bakePreview() noexcept
    {
        for (int i = 0; i < kPreviewPoints; ++i)
        {
            const float norm = static_cast<float>(i) / static_cast<float>(kPreviewPoints - 1);
            const double beat = static_cast<double>(norm) * totalBeats;
            float plat = 0.0f;
            float fader = 0.0f;

            for (uint16_t e = 0; e < numEvents; ++e)
            {
                const auto& ev = events[e];
                if (beat >= ev.startBeat && beat <= ev.startBeat + ev.durationBeats)
                {
                    const float u = static_cast<float>((beat - ev.startBeat) / std::max(0.001, ev.durationBeats));
                    plat = ev.evaluatePlatterOffset(u);
                    float a = 0.0f, r = 0.0f, b = 0.0f;
                    fader = ev.evaluateFaderTarget(u, a, r, b);
                    break;
                }
            }
            previewPlatter[static_cast<size_t>(i)] = std::clamp(plat, -1.0f, 1.0f);
            previewFader[static_cast<size_t>(i)] = std::clamp(fader, 0.0f, 1.0f);
        }
    }
};

} // namespace sm4
