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
    Top,    ///< Full-width bar at the top.
    Rail,   ///< Strip down the whole left edge, under the top bars. A compact window has none.
    Fill,   ///< Whatever the others leave.
    Bottom, ///< Bar across the foot of the window, right of the rail and under the rest.
    Left,   ///< Side column between the rail and the Fill panel. A compact window has none.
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
    Region region = Region::Fill;
    float  size   = 0.0f; ///< Height of a Top or Bottom bar, width of a Rail.
};

struct LayoutInput
{
    float width  = 0.0f; ///< Window size in screen pixels.
    float height = 0.0f;
    float scale  = 1.0f; ///< Screen pixels per design pixel.
    bool  sidebar = true; ///< False gives the room of the Left panels to the rest.
};

struct LayoutResult
{
    std::vector<Rect> panels;          ///< One per panel, in the order given.
    bool              compact = false; ///< Narrow or short: there is no room for a rail.
};

/// @brief Positions every panel inside the window. Top bars and the rail touch its edges; the rest
/// keep a margin.
/// @return Rectangles in screen pixels from the window's corner. An empty one is not shown.
[[nodiscard]] LayoutResult solveLayout(std::span<const PanelSpec> panels, const LayoutInput& input);

/// @brief True if two cards can share a row and still show their titles.
/// @param width Room for the cards, in screen pixels.
[[nodiscard]] bool cardsFitInPairs(float width, float scale);

/// @brief Cards in each row of a compact window: two while each stays wide enough to read.
/// @param width Room for the cards, in screen pixels.
[[nodiscard]] std::size_t compactCardsPerRow(float width, std::size_t count, float scale);

/// @brief Columns of the statistics of a card: one row of five, or two rows where it is too narrow.
/// @param width Room for them, in screen pixels.
[[nodiscard]] std::size_t figureColumns(float width, float scale);

} // namespace Sortly::ui::layout
