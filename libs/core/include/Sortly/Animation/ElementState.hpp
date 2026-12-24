// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Animation/BarMotion.hpp"
#include "Sortly/SortTypes.hpp"

#include <cstddef>
#include <cstdint>

namespace Sortly {

/// @brief What an element is doing, from background to foreground.
enum class ElementState : std::uint8_t { Idle, Placed, Pivot, Compare, Write, Sorted, Count };

/// @brief State of the element in @p slot.
/// @param motion     Its bars; nullptr when they are not animated.
/// @param sweptCount Elements the completion sweep has reached once the playback has finished.
[[nodiscard]] ElementState elementState(const SortPlayback& playback, const BarMotion* motion,
                                        std::size_t slot, std::size_t sweptCount);

} // namespace Sortly
