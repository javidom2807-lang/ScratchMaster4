#pragma once

#include "../Core/FastRandom.h"
#include "../Core/ScratchTypes.h"
#include "Humanizer.h"
#include <array>

namespace sm4
{

/**
 * BPM-synced Markov Chain phrase generator creating organic 1, 2, or 4 bar
 * turntablist scratch routines with non-linear Bezier trajectories and anti-repetition memory.
 */
class MarkovPhraseGenerator
{
public:
    MarkovPhraseGenerator();

    void reseed(uint64_t newSeed) noexcept;

    /**
     * Fill `outPhrase` with a completely new musical scratch phrase (no heap allocations).
     */
    void generatePhrase(PhraseData& outPhrase,
                        ScratchStyle style,
                        int numBars,
                        float intensityNorm,
                        float humanizeNorm,
                        double bpm) noexcept;

private:
    ScratchTechnique chooseNextTechnique(ScratchStyle style,
                                         ScratchTechnique prev,
                                         float intensityNorm,
                                         double beatPos,
                                         double totalBeats,
                                         int currentBar) noexcept;

    double chooseDurationBeats(ScratchTechnique tech,
                               ScratchStyle style,
                               float intensityNorm,
                               double remainingBeats) noexcept;

    void buildTechniqueGesture(ScratchEvent& ev,
                               ScratchTechnique tech,
                               float intensityNorm,
                               float humanizeNorm,
                               double bpm) noexcept;

    FastRandom rng;
    Humanizer humanizer;
    uint32_t epochCounter = 0;

    // Anti-repetition history memory across recent bars
    std::array<float, kNumTechniques> recentUsagePenalty {};
    ScratchTechnique lastPhraseOpener = ScratchTechnique::Rest;
};

} // namespace sm4
