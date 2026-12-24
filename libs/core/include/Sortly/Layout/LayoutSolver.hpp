// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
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
    float  minWidth   = 0.0f; ///< It narrows down to this before the window turns compact; 0 = fixed.
    float  height     = 0.0f; ///< Of a Top bar.
    float  compactHeight = 0.0f;       ///< Of a Top bar in a compact window or in preview; 0 = same as height.
    const char* tab      = nullptr;    ///< Name in the tab bar of a compact window.
};

struct LayoutInput
{
    float width     = 0.0f; ///< Window size in screen pixels.
    float height    = 0.0f;
    float scale     = 1.0f; ///< Screen pixels per design pixel.
    bool  preview   = false; ///< Show only the Top bars, in one row, and the Fill panel.
    std::size_t tab = 0;     ///< In a compact window, which non-Top panel is on screen.
};

struct LayoutResult
{
    std::vector<Rect> panels;         ///< One per panel, in the order given.
    Rect              tabBar;         ///< Empty unless compact.
    bool              compact = false; ///< One panel at a time, chosen from the tab bar.
};

/// @brief Positions every panel inside the window. Top bars touch its edges; the rest keep a margin.
/// @return Rectangles in screen pixels from the window's corner. An empty one is not shown.
[[nodiscard]] LayoutResult solveLayout(std::span<const PanelSpec> panels, const LayoutInput& input);

/// @brief True if two cards can share a row and still show their titles.
/// @param width Room for the cards, in screen pixels.
[[nodiscard]] bool cardsFitInPairs(float width, float scale);

/// @brief How far a column has to pack its contents so they fit without scrolling: 0 not at all, 1 all
/// the way.
/// @param fullHeight Height of the contents unpacked.
/// @param savings    Height that packing all the way takes off.
[[nodiscard]] float packingToFit(float fullHeight, float room, float savings);

/// @brief Cards in each row of a compact window: two while each stays wide enough to read.
/// @param width Room for the cards, in screen pixels.
[[nodiscard]] std::size_t compactCardsPerRow(float width, std::size_t count, float scale);

} // namespace Sortly::ui::layout
