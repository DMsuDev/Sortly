// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace Sortly::ui::layout {

enum class Region : std::uint8_t
{
    Top,  ///< Full-width bar at the top.
    Left, ///< Column.
    Fill, ///< Whatever the columns leave.
    Right, ///< Column.
};

struct Rect
{
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
};

/// @brief Where a panel goes and how big it is, in design pixels.
struct PanelSpec
{
    Region region     = Region::Fill;
    float  width      = 0.0f; ///< Of a Left or Right column.
    float  height     = 0.0f; ///< Of a Top bar, or of a column once stacked.
    float  stackBelow = 0.0f; ///< At this window width or less a column moves to the bottom; 0 = never.
};

struct LayoutInput
{
    float width     = 0.0f; ///< Window size in screen pixels.
    float height    = 0.0f;
    float scale     = 1.0f; ///< Screen pixels per design pixel.
    float edgeInset = 0.0f; ///< Resize border of the window, in design pixels.
};

/// @brief Positions every panel inside the window. Top bars touch its edges; the rest keep a margin.
/// @return One rectangle per panel, in the order given, in screen pixels from the window's corner.
[[nodiscard]] std::vector<Rect> solveLayout(std::span<const PanelSpec> panels, const LayoutInput& input);

} // namespace Sortly::ui::layout
