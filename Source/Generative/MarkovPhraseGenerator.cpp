#include "MarkovPhraseGenerator.h"
#include "StyleMatrices.h"
#include <algorithm>
#include <cmath>

namespace sm4
{

MarkovPhraseGenerator::MarkovPhraseGenerator()
    : rng(0x5C4A7C40BEEF1337ULL)
{
    recentUsagePenalty.fill(0.0f);
}

void MarkovPhraseGenerator::reseed(uint64_t newSeed) noexcept
{
    rng.seed(newSeed);
}

void MarkovPhraseGenerator::generatePhrase(PhraseData& outPhrase,
                                           ScratchStyle style,
                                           int numBars,
                                           float intensityNorm,
                                           float humanizeNorm,
                                           double bpm) noexcept
{
    const int clampedBars = (numBars == 1 || numBars == 4) ? numBars : 2;
    const double totalBeats = static_cast<double>(clampedBars * 4);
    const double safeBpm = std::clamp(bpm, 50.0, 220.0);

    outPhrase.epoch = ++epochCounter;
    outPhrase.numBars = clampedBars;
    outPhrase.totalBeats = totalBeats;
    outPhrase.style = style;
    outPhrase.numEvents = 0;

    // Decay prior-phrase penalties so techniques stay fresh across loops
    for (float& p : recentUsagePenalty)
        p *= 0.45f;

    // Pick opening technique distinct from previous phrase opener
    ScratchTechnique prevTech = lastPhraseOpener;
    double cursorBeat = 0.0;
    uint16_t count = 0;

    while (cursorBeat < totalBeats - 0.12 && count < kMaxEventsPerPhrase)
    {
        const double remaining = totalBeats - cursorBeat;
        const int currentBar = static_cast<int>(cursorBeat / 4.0);

        ScratchTechnique chosen = chooseNextTechnique(style, prevTech, intensityNorm, cursorBeat, totalBeats, currentBar);
        if (count == 0 && chosen == ScratchTechnique::Rest && rng.chance(0.7f))
            chosen = (style == ScratchStyle::BattleAgg) ? ScratchTechnique::Flare2Click : ScratchTechnique::BabyScratch;

        double dur = chooseDurationBeats(chosen, style, intensityNorm, remaining);
        if (dur <= 0.1)
            break;

        ScratchEvent& ev = outPhrase.events[count];
        ev = ScratchEvent{};
        ev.technique = chosen;
        ev.startBeat = cursorBeat;
        ev.durationBeats = dur;

        buildTechniqueGesture(ev, chosen, intensityNorm, humanizeNorm, safeBpm);

        // Apply humanized timing offset (±5..18 ms relative to grid) except very start of bar 0
        if (count > 0)
        {
            const double offsetMs = humanizer.computeTimingOffsetMs(rng, humanizeNorm);
            ev.timingOffsetMs = offsetMs;
            const double offsetBeats = (offsetMs * 0.001) * (safeBpm / 60.0);
            ev.startBeat = std::clamp(cursorBeat + offsetBeats, 0.0, std::max(0.0, totalBeats - 0.12));
        }

        // Accumulate anti-repetition penalty for chosen technique
        recentUsagePenalty[static_cast<size_t>(chosen)] += 0.65f;
        if (count == 0)
            lastPhraseOpener = chosen;

        prevTech = chosen;
        cursorBeat += dur;
        ++count;
    }

    // Populate nextTechnique labels for UI readout ("2-CLICK FLARE -> CHIRP")
    for (uint16_t i = 0; i < count; ++i)
    {
        const uint16_t nextIdx = (i + 1u < count) ? (i + 1u) : 0u;
        outPhrase.events[i].nextTechnique = outPhrase.events[nextIdx].technique;
    }

    outPhrase.numEvents = count;
    outPhrase.bakePreview();
}

ScratchTechnique MarkovPhraseGenerator::chooseNextTechnique(ScratchStyle style,
                                                            ScratchTechnique prev,
                                                            float intensityNorm,
                                                            double beatPos,
                                                            double totalBeats,
                                                            int /*currentBar*/) noexcept
{
    const size_t sIdx = static_cast<size_t>(std::min<uint8_t>(static_cast<uint8_t>(style), kNumStyles - 1));
    const size_t pIdx = static_cast<size_t>(std::min<uint8_t>(static_cast<uint8_t>(prev), kNumTechniques - 1));

    const auto& row = kStyleTransitionMatrices[sIdx][pIdx];
    std::array<float, kNumTechniques> weights {};
    float sum = 0.0f;

    const float remaining = static_cast<float>(totalBeats - beatPos);
    const bool nearPhraseEnd = remaining <= 1.25f;

    for (int i = 0; i < kNumTechniques; ++i)
    {
        float w = row[static_cast<size_t>(i)];

        // Intensity modulates density, rests, and battle complexity
        const auto tech = static_cast<ScratchTechnique>(i);
        if (tech == ScratchTechnique::Rest)
            w *= (1.65f - 1.15f * intensityNorm); // more breath at lower intensity
        else if (tech == ScratchTechnique::Flare1Click || tech == ScratchTechnique::Flare2Click)
            w *= (0.35f + 1.35f * intensityNorm);
        else if (tech == ScratchTechnique::Drag)
            w *= (1.35f - 0.65f * intensityNorm);
        else if (tech == ScratchTechnique::Spinback)
            w *= nearPhraseEnd ? (0.4f + 1.8f * intensityNorm) : 0.12f;

        // Strong anti-repetition penalty for consecutive identical technique or heavy recent use
        if (i == static_cast<int>(prev))
            w *= 0.18f;

        const float penalty = recentUsagePenalty[static_cast<size_t>(i)];
        w *= 1.0f / (1.0f + penalty * 1.15f);

        weights[static_cast<size_t>(i)] = std::max(0.001f, w);
        sum += weights[static_cast<size_t>(i)];
    }

    float pick = rng.nextFloat() * sum;
    for (int i = 0; i < kNumTechniques; ++i)
    {
        pick -= weights[static_cast<size_t>(i)];
        if (pick <= 0.0f)
            return static_cast<ScratchTechnique>(i);
    }
    return ScratchTechnique::BabyScratch;
}

double MarkovPhraseGenerator::chooseDurationBeats(ScratchTechnique tech,
                                                  ScratchStyle style,
                                                  float intensityNorm,
                                                  double remainingBeats) noexcept
{
    double dur = 0.5;
    const bool agg = (style == ScratchStyle::BattleAgg);

    switch (tech)
    {
        case ScratchTechnique::Rest:
            dur = rng.chance(0.55f - 0.25f * intensityNorm) ? 0.5 : 0.25;
            break;
        case ScratchTechnique::BabyScratch:
            dur = rng.chance(agg ? 0.7f : 0.45f) ? 0.5 : 1.0;
            break;
        case ScratchTechnique::Chirp:
            dur = rng.chance(0.65f) ? 0.5 : 0.25;
            break;
        case ScratchTechnique::Transform:
            dur = rng.chance(0.6f) ? 1.0 : 0.75;
            break;
        case ScratchTechnique::Forward:
            dur = rng.chance(0.55f) ? 0.5 : 1.0;
            break;
        case ScratchTechnique::StutterRelease:
            dur = rng.chance(0.5f) ? 0.5 : 0.75;
            break;
        case ScratchTechnique::Flare1Click:
            dur = rng.chance(0.6f) ? 0.5 : 1.0;
            break;
        case ScratchTechnique::Flare2Click:
            dur = rng.chance(agg ? 0.55f : 0.35f) ? 0.5 : 1.0;
            break;
        case ScratchTechnique::Drag:
            dur = rng.chance(0.6f) ? 1.0 : 1.5;
            break;
        case ScratchTechnique::Spinback:
            dur = 1.0;
            break;
        default:
            dur = 0.5;
            break;
    }

    return std::min(dur, remainingBeats);
}

void MarkovPhraseGenerator::buildTechniqueGesture(ScratchEvent& ev,
                                                  ScratchTechnique tech,
                                                  float intensityNorm,
                                                  float humanizeNorm,
                                                  double /*bpm*/) noexcept
{
    ev.amplitudeScale = humanizer.computeAmplitudeScale(rng, humanizeNorm, 0.78f, 1.18f);
    ev.speedBias = humanizer.computeSpeedBias(rng, humanizeNorm);
    ev.isSpinback = 0.0f;

    const auto addFader = [&](float s, float e, float level = 1.0f, float atk = 1.6f, float rel = 1.7f)
    {
        if (ev.numFaderSegments >= kMaxFaderSegments)
            return;
        FaderSegment seg;
        seg.openStart = s;
        seg.openEnd = e;
        seg.targetLevel = level;
        seg.attackMs = atk;
        seg.releaseMs = rel;
        ev.faderSegments[ev.numFaderSegments++] = humanizer.humanizeFaderSegment(seg, rng, humanizeNorm);
    };

    switch (tech)
    {
        case ScratchTechnique::Rest:
        {
            ev.numMotionCurves = 1;
            ev.motionCurves[0] = humanizer.humanizeBezier({ 0.0f, -0.04f, 0.02f, 0.0f }, rng, humanizeNorm, 0.05f);
            ev.numFaderSegments = 0; // true breath silence
            break;
        }
        case ScratchTechnique::BabyScratch:
        {
            // Push forward & pull back with rounded inertial reversal (never linear or pure sine)
            const float peak = rng.nextRange(0.58f, 0.92f);
            ev.numMotionCurves = 2;
            ev.curveSplitU[0] = rng.nextRange(0.46f, 0.54f);
            ev.motionCurves[0] = humanizer.humanizeBezier({ -0.20f, 0.15f, peak * 1.08f, peak }, rng, humanizeNorm);
            ev.motionCurves[1] = humanizer.humanizeBezier({ peak, peak * 0.85f, -0.05f, -0.22f }, rng, humanizeNorm);
            addFader(0.03f, 0.97f, 1.0f, 2.2f, 2.4f);
            break;
        }
        case ScratchTechnique::Chirp:
        {
            // Classic Chirp: crisp forward closing fader RIGHT at apex, sharp open pull back
            const float peak = rng.nextRange(0.68f, 0.96f);
            ev.numMotionCurves = 2;
            ev.curveSplitU[0] = rng.nextRange(0.44f, 0.52f);
            ev.motionCurves[0] = humanizer.humanizeBezier({ -0.15f, 0.48f, peak * 1.12f, peak }, rng, humanizeNorm, 0.12f);
            ev.motionCurves[1] = humanizer.humanizeBezier({ peak, peak * 0.52f, -0.12f, -0.18f }, rng, humanizeNorm, 0.12f);
            addFader(0.02f, ev.curveSplitU[0] - 0.05f, 1.0f, 1.3f, 1.2f);
            addFader(ev.curveSplitU[0] + 0.05f, 0.94f, 1.0f, 1.2f, 1.4f);
            break;
        }
        case ScratchTechnique::Transform:
        {
            // Long expressive forward drag carved into 3 to 5 rhythmic fader slices
            const float peak = rng.nextRange(0.75f, 1.0f);
            ev.numMotionCurves = 2;
            ev.curveSplitU[0] = 0.72f;
            ev.motionCurves[0] = humanizer.humanizeBezier({ -0.35f, -0.05f, 0.65f, peak }, rng, humanizeNorm);
            ev.motionCurves[1] = humanizer.humanizeBezier({ peak, 0.45f, -0.10f, -0.35f }, rng, humanizeNorm);

            const int slices = rng.nextInt(3, intensityNorm > 0.65f ? 5 : 4);
            const float span = 0.92f / static_cast<float>(slices);
            for (int s = 0; s < slices; ++s)
            {
                const float st = 0.03f + static_cast<float>(s) * span;
                const float en = st + span * rng.nextRange(0.42f, 0.64f);
                addFader(st, en, 1.0f, 1.1f, 1.1f);
            }
            break;
        }
        case ScratchTechnique::Forward:
        {
            // Forward throw (open) + quiet fast pullback (closed)
            const float peak = rng.nextRange(0.72f, 0.98f);
            ev.numMotionCurves = 2;
            ev.curveSplitU[0] = rng.nextRange(0.55f, 0.66f);
            ev.motionCurves[0] = humanizer.humanizeBezier({ -0.30f, 0.10f, peak * 0.95f, peak }, rng, humanizeNorm);
            ev.motionCurves[1] = humanizer.humanizeBezier({ peak, 0.30f, -0.38f, -0.30f }, rng, humanizeNorm);
            addFader(0.02f, ev.curveSplitU[0] - 0.04f, 1.0f, 1.4f, 1.5f);
            break;
        }
        case ScratchTechnique::StutterRelease:
        {
            // 2 rapid cue stutters launching into a clean motor release
            ev.numMotionCurves = 3;
            ev.curveSplitU[0] = 0.28f;
            ev.curveSplitU[1] = 0.54f;
            ev.motionCurves[0] = humanizer.humanizeBezier({ -0.12f, 0.32f, 0.25f, -0.10f }, rng, humanizeNorm);
            ev.motionCurves[1] = humanizer.humanizeBezier({ -0.10f, 0.38f, 0.30f, -0.08f }, rng, humanizeNorm);
            ev.motionCurves[2] = humanizer.humanizeBezier({ -0.08f, 0.42f, 0.78f, 0.96f }, rng, humanizeNorm);
            addFader(0.02f, 0.21f, 1.0f, 1.1f, 1.2f);
            addFader(0.28f, 0.47f, 1.0f, 1.1f, 1.2f);
            addFader(0.54f, 0.96f, 1.0f, 1.2f, 2.1f);
            break;
        }
        case ScratchTechnique::Flare1Click:
        {
            // 1-Click Flare: 1 razor click mid-push & 1 mid-pull (4 distinct sounds)
            const float peak = rng.nextRange(0.75f, 0.98f);
            ev.numMotionCurves = 2;
            ev.curveSplitU[0] = 0.50f;
            ev.motionCurves[0] = humanizer.humanizeBezier({ -0.25f, 0.35f, peak * 1.05f, peak }, rng, humanizeNorm);
            ev.motionCurves[1] = humanizer.humanizeBezier({ peak, peak * 0.78f, -0.12f, -0.25f }, rng, humanizeNorm);
            addFader(0.00f, 0.21f, 1.0f, 1.0f, 1.0f);
            addFader(0.28f, 0.71f, 1.0f, 1.0f, 1.0f);
            addFader(0.78f, 1.00f, 1.0f, 1.0f, 1.0f);
            break;
        }
        case ScratchTechnique::Flare2Click:
        {
            // 2-Click Flare: 2 razor clicks on push AND 2 on pull (6 crisp battle sounds!)
            const float peak = rng.nextRange(0.78f, 1.0f);
            ev.numMotionCurves = 2;
            ev.curveSplitU[0] = 0.50f;
            ev.motionCurves[0] = humanizer.humanizeBezier({ -0.28f, 0.38f, peak * 1.06f, peak }, rng, humanizeNorm, 0.10f);
            ev.motionCurves[1] = humanizer.humanizeBezier({ peak, peak * 0.72f, -0.15f, -0.28f }, rng, humanizeNorm, 0.10f);
            addFader(0.00f, 0.13f, 1.0f, 1.0f, 1.0f);
            addFader(0.19f, 0.31f, 1.0f, 1.0f, 1.0f);
            addFader(0.37f, 0.62f, 1.0f, 1.0f, 1.0f);
            addFader(0.68f, 0.80f, 1.0f, 1.0f, 1.0f);
            addFader(0.86f, 1.00f, 1.0f, 1.0f, 1.0f);
            break;
        }
        case ScratchTechnique::Drag:
        {
            // Heavy, slow downward pitch drag with expressive fader swell
            ev.numMotionCurves = 2;
            ev.curveSplitU[0] = 0.78f;
            ev.motionCurves[0] = humanizer.humanizeBezier({ 0.45f, 0.18f, -0.58f, -0.92f }, rng, humanizeNorm);
            ev.motionCurves[1] = humanizer.humanizeBezier({ -0.92f, -0.45f, 0.05f, 0.0f }, rng, humanizeNorm);
            addFader(0.04f, 0.82f, 0.95f, 2.6f, 2.8f);
            break;
        }
        case ScratchTechnique::Spinback:
        {
            // Free reverse spinback whip with exponential decay
            ev.isSpinback = 1.0f;
            ev.numMotionCurves = 1;
            ev.motionCurves[0] = { 0.35f, -0.35f, -0.85f, -1.0f };
            addFader(0.00f, 0.88f, 1.0f, 1.2f, 2.9f);
            break;
        }
        default:
            break;
    }
}

} // namespace sm4
