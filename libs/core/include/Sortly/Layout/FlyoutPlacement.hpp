// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Layout/LayoutSolver.hpp"

#include <cstdint>

namespace Sortly::ui::layout {

/// @brief Edge a floating window comes out of.
enum class FlyoutSide : std::uint8_t
{
    Left,   ///< Beside the rail.
    Up,     ///< Above the playback bar, at its right end.
    Bottom, ///< Sheet across a compact window.
};

struct FlyoutInput
{
    FlyoutSide side    = FlyoutSide::Left;
    Rect       bounds;           ///< Room the window may cover.
    float      anchorY = 0.0f;   ///< Height of the icon that opened it; only Left uses it.
    float      width   = 0.0f;   ///< Wanted; Bottom takes the whole width instead.
    float      content = 0.0f;   ///< Height that shows everything.
};

/// @brief Where a floating window goes, never leaving its bounds. All in screen pixels.
[[nodiscard]] Rect placeFlyout(const FlyoutInput& input);

} // namespace Sortly::ui::layout
