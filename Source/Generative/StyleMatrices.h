#pragma once

#include "../Core/ScratchTypes.h"
#include <array>

namespace sm4
{

using TransitionMatrix = std::array<std::array<float, kNumTechniques>, kNumTechniques>;

/**
 * Markov transition matrices per DJ style.
 * Order:
 *  0: Rest / Breath
 *  1: BabyScratch
 *  2: Chirp
 *  3: Transform
 *  4: Forward
 *  5: StutterRelease
 *  6: Flare1Click
 *  7: Flare2Click
 *  8: Drag
 *  9: Spinback
 */
inline constexpr std::array<TransitionMatrix, kNumStyles> kStyleTransitionMatrices {{
    // ── 0: BOOM BAP (musical pockets, classic baby/forward/chirp/drag) ──
    {{
        { 0.08f, 0.28f, 0.16f, 0.10f, 0.20f, 0.05f, 0.03f, 0.01f, 0.08f, 0.01f }, // Rest
        { 0.18f, 0.06f, 0.22f, 0.10f, 0.18f, 0.06f, 0.06f, 0.01f, 0.12f, 0.01f }, // Baby
        { 0.16f, 0.22f, 0.05f, 0.14f, 0.14f, 0.08f, 0.08f, 0.02f, 0.09f, 0.02f }, // Chirp
        { 0.20f, 0.16f, 0.18f, 0.04f, 0.14f, 0.10f, 0.06f, 0.02f, 0.08f, 0.02f }, // Transform
        { 0.18f, 0.24f, 0.18f, 0.10f, 0.04f, 0.06f, 0.05f, 0.01f, 0.12f, 0.02f }, // Forward
        { 0.22f, 0.20f, 0.18f, 0.12f, 0.12f, 0.02f, 0.04f, 0.01f, 0.07f, 0.02f }, // Stutter
        { 0.20f, 0.18f, 0.22f, 0.12f, 0.10f, 0.06f, 0.02f, 0.03f, 0.05f, 0.02f }, // Flare1
        { 0.24f, 0.14f, 0.24f, 0.12f, 0.10f, 0.06f, 0.04f, 0.01f, 0.03f, 0.02f }, // Flare2
        { 0.20f, 0.22f, 0.14f, 0.10f, 0.16f, 0.06f, 0.04f, 0.01f, 0.03f, 0.04f }, // Drag
        { 0.45f, 0.20f, 0.12f, 0.08f, 0.08f, 0.02f, 0.02f, 0.01f, 0.02f, 0.00f }  // Spinback
    }},
    // ── 1: RAP GROOVE (head-nodding bounce, chirps, transforms, balanced rests) ──
    {{
        { 0.06f, 0.22f, 0.22f, 0.16f, 0.14f, 0.06f, 0.06f, 0.02f, 0.05f, 0.01f }, // Rest
        { 0.16f, 0.05f, 0.24f, 0.16f, 0.14f, 0.08f, 0.08f, 0.02f, 0.06f, 0.01f }, // Baby
        { 0.14f, 0.18f, 0.05f, 0.20f, 0.12f, 0.08f, 0.12f, 0.04f, 0.05f, 0.02f }, // Chirp
        { 0.16f, 0.14f, 0.22f, 0.04f, 0.12f, 0.10f, 0.12f, 0.04f, 0.04f, 0.02f }, // Transform
        { 0.16f, 0.20f, 0.20f, 0.16f, 0.04f, 0.08f, 0.06f, 0.02f, 0.07f, 0.01f }, // Forward
        { 0.18f, 0.16f, 0.20f, 0.16f, 0.10f, 0.02f, 0.08f, 0.04f, 0.04f, 0.02f }, // Stutter
        { 0.16f, 0.12f, 0.24f, 0.14f, 0.08f, 0.08f, 0.04f, 0.08f, 0.04f, 0.02f }, // Flare1
        { 0.20f, 0.10f, 0.24f, 0.12f, 0.08f, 0.08f, 0.08f, 0.02f, 0.04f, 0.04f }, // Flare2
        { 0.18f, 0.18f, 0.18f, 0.12f, 0.14f, 0.08f, 0.06f, 0.02f, 0.02f, 0.02f }, // Drag
        { 0.42f, 0.16f, 0.18f, 0.10f, 0.08f, 0.02f, 0.02f, 0.01f, 0.01f, 0.00f }  // Spinback
    }},
    // ── 2: BATTLE AGG. (DMC flair: rapid flares, sharp chirps, transforms, spinbacks) ──
    {{
        { 0.04f, 0.10f, 0.22f, 0.16f, 0.06f, 0.08f, 0.16f, 0.14f, 0.02f, 0.02f }, // Rest
        { 0.08f, 0.03f, 0.22f, 0.16f, 0.08f, 0.10f, 0.16f, 0.12f, 0.03f, 0.02f }, // Baby
        { 0.08f, 0.08f, 0.05f, 0.18f, 0.06f, 0.10f, 0.20f, 0.18f, 0.03f, 0.04f }, // Chirp
        { 0.10f, 0.08f, 0.20f, 0.04f, 0.06f, 0.12f, 0.18f, 0.16f, 0.03f, 0.03f }, // Transform
        { 0.10f, 0.10f, 0.22f, 0.16f, 0.02f, 0.10f, 0.14f, 0.12f, 0.02f, 0.02f }, // Forward
        { 0.12f, 0.08f, 0.20f, 0.14f, 0.06f, 0.03f, 0.18f, 0.14f, 0.02f, 0.03f }, // Stutter
        { 0.09f, 0.07f, 0.24f, 0.16f, 0.05f, 0.09f, 0.04f, 0.20f, 0.02f, 0.04f }, // Flare1
        { 0.12f, 0.06f, 0.26f, 0.14f, 0.04f, 0.10f, 0.18f, 0.04f, 0.02f, 0.04f }, // Flare2
        { 0.10f, 0.08f, 0.18f, 0.14f, 0.08f, 0.10f, 0.14f, 0.12f, 0.02f, 0.04f }, // Drag
        { 0.36f, 0.10f, 0.20f, 0.10f, 0.04f, 0.06f, 0.08f, 0.04f, 0.02f, 0.00f }  // Spinback
    }},
    // ── 3: STREET CUTS (syncopated transforms, stutters, raw flares & drags) ──
    {{
        { 0.08f, 0.16f, 0.16f, 0.20f, 0.10f, 0.12f, 0.08f, 0.04f, 0.05f, 0.01f }, // Rest
        { 0.14f, 0.04f, 0.18f, 0.20f, 0.12f, 0.12f, 0.08f, 0.04f, 0.06f, 0.02f }, // Baby
        { 0.12f, 0.14f, 0.04f, 0.22f, 0.10f, 0.14f, 0.10f, 0.06f, 0.06f, 0.02f }, // Chirp
        { 0.14f, 0.12f, 0.18f, 0.04f, 0.10f, 0.16f, 0.12f, 0.06f, 0.06f, 0.02f }, // Transform
        { 0.16f, 0.16f, 0.16f, 0.18f, 0.03f, 0.12f, 0.08f, 0.03f, 0.06f, 0.02f }, // Forward
        { 0.16f, 0.12f, 0.16f, 0.18f, 0.08f, 0.03f, 0.12f, 0.06f, 0.07f, 0.02f }, // Stutter
        { 0.14f, 0.10f, 0.20f, 0.16f, 0.08f, 0.12f, 0.03f, 0.09f, 0.05f, 0.03f }, // Flare1
        { 0.18f, 0.10f, 0.20f, 0.14f, 0.08f, 0.12f, 0.10f, 0.02f, 0.04f, 0.02f }, // Flare2
        { 0.16f, 0.14f, 0.14f, 0.16f, 0.10f, 0.12f, 0.08f, 0.04f, 0.02f, 0.04f }, // Drag
        { 0.40f, 0.14f, 0.14f, 0.14f, 0.06f, 0.06f, 0.04f, 0.01f, 0.01f, 0.00f }  // Spinback
    }}
}};

} // namespace sm4
