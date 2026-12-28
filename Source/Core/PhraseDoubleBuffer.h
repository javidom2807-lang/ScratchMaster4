#pragma once

#include "ScratchTypes.h"
#include <array>
#include <atomic>

namespace sm4
{

/**
 * Lock-free double-buffered PhraseData pool.
 *
 * Producer (background / message thread) writes into the inactive slot and publishes
 * its index via release semantics.
 * Consumer (audio thread / processBlock) reads the active slot without locks or allocations,
 * and swaps atomically at phrase boundaries (or immediately on manual Re-roll).
 * GUI reads the published active slot for dashed upcoming Bezier trajectory previews.
 */
class PhraseDoubleBuffer
{
public:
    PhraseDoubleBuffer() noexcept = default;

    /** Producer: returns a mutable reference to the currently inactive slot. */
    PhraseData& getInactiveSlotForWriting() noexcept
    {
        const int active = activeIndex.load(std::memory_order_acquire);
        return slots[static_cast<size_t>(1 - active)];
    }

    /** Producer: publish newly written inactive slot for seamless swap on audio thread. */
    void publishPendingSlot(bool swapImmediately) noexcept
    {
        const int active = activeIndex.load(std::memory_order_acquire);
        const int nextIdx = 1 - active;
        pendingImmediateSwap.store(swapImmediately, std::memory_order_release);
        pendingIndex.store(nextIdx, std::memory_order_release);
        requestNextPhrase.store(false, std::memory_order_release);
    }

    /** Producer: overwrite initial active slot before playback begins (non-RT setup). */
    void setInitialPhrase(const PhraseData& phrase) noexcept
    {
        slots[0] = phrase;
        slots[1] = phrase;
        activeIndex.store(0, std::memory_order_release);
        pendingIndex.store(-1, std::memory_order_release);
        pendingImmediateSwap.store(false, std::memory_order_release);
        requestNextPhrase.store(false, std::memory_order_release);
        activeEpoch.store(phrase.epoch, std::memory_order_release);
    }

    /** Consumer (audio thread): check if a new phrase is ready and swap if allowed. */
    bool trySwapOnAudioThread(bool atPhraseBoundary) noexcept
    {
        const int pending = pendingIndex.load(std::memory_order_acquire);
        if (pending < 0 || pending > 1)
            return false;

        const bool immediate = pendingImmediateSwap.load(std::memory_order_acquire);
        if (!atPhraseBoundary && !immediate)
            return false;

        activeIndex.store(pending, std::memory_order_release);
        pendingIndex.store(-1, std::memory_order_release);
        pendingImmediateSwap.store(false, std::memory_order_release);
        activeEpoch.store(slots[static_cast<size_t>(pending)].epoch, std::memory_order_release);
        return true;
    }

    /** Consumer (audio thread): immutable reference to active phrase. */
    const PhraseData& getActivePhrase() const noexcept
    {
        const int idx = activeIndex.load(std::memory_order_acquire);
        return slots[static_cast<size_t>(idx)];
    }

    /** Audio thread signals generator to bake a fresh phrase into the idle slot. */
    void signalNeedNextPhrase() noexcept
    {
        requestNextPhrase.store(true, std::memory_order_release);
    }

    bool consumeNeedNextPhrase() noexcept
    {
        return requestNextPhrase.exchange(false, std::memory_order_acq_rel);
    }

    bool hasPendingPhrase() const noexcept
    {
        return pendingIndex.load(std::memory_order_acquire) >= 0;
    }

    uint32_t getActiveEpoch() const noexcept
    {
        return activeEpoch.load(std::memory_order_acquire);
    }

private:
    std::array<PhraseData, 2> slots {};
    std::atomic<int> activeIndex { 0 };
    std::atomic<int> pendingIndex { -1 };
    std::atomic<bool> pendingImmediateSwap { false };
    std::atomic<bool> requestNextPhrase { false };
    std::atomic<uint32_t> activeEpoch { 0 };
};

} // namespace sm4
