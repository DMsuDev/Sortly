// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Animation/ElementState.hpp"

#include <cmath>
#include <utility>

namespace Sortly {

namespace {

// Settled, and its bar is where the value says it should be.
[[nodiscard]] bool isPlaced(const SortPlayback& playback, const BarMotion* motion, std::size_t slot)
{
    if (!playback.isSettled(slot))
        return false;
    if (!motion || slot >= motion->size())
        return true;

    const std::size_t bar = motion->owner(slot);
    return std::abs(motion->x(bar) - static_cast<float>(slot)) < 0.05f &&
           std::abs(motion->height(bar) - static_cast<float>(playback.getData()[slot])) < 0.5f;
}

} // namespace

ElementState elementState(const SortPlayback& playback, const BarMotion* motion, std::size_t slot,
                          std::size_t sweptCount)
{
    if (playback.isFinished())
        return slot < sweptCount ? ElementState::Sorted : ElementState::Placed;
    if (playback.isStopped())
        return ElementState::Idle;

    const int index = static_cast<int>(slot);
    if (playback.getMarkIndex(sortrace::MarkRole::Pivot) == index)
        return ElementState::Pivot;

    const SortOperation* op = playback.getCurrentOperation();
    if (op && (op->indexA == index || op->indexB == index))
    {
        switch (op->type)
        {
            case SortOperationType::Compare:   return ElementState::Compare;
            case SortOperationType::Swap:
            case SortOperationType::Overwrite: return ElementState::Write;
            case SortOperationType::MarkSet:
            case SortOperationType::MarkClear: return ElementState::Pivot;
            case SortOperationType::Sorted:    return ElementState::Sorted;
        }
        std::unreachable();
    }

    return isPlaced(playback, motion, slot) ? ElementState::Placed : ElementState::Idle;
}

} // namespace Sortly
