// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

/// Where each content of the workspace sits: change these two lines to rearrange it.
namespace Sortly::ui::layout {

struct Distribution
{
    bool sidebarAlgorithms; ///< The algorithm list is in the side column; if not, in the rail.
    bool sidebarArray;      ///< Array size and "New array": side column, or playback bar.
    bool cardFigures;       ///< Each card shows its figures under the plot.
};

inline constexpr Distribution kSidebar{ .sidebarAlgorithms = true, .sidebarArray = true, .cardFigures = true };
/// With the column closed, and in a compact window, which has no room for one.
inline constexpr Distribution kRailOnly{ .sidebarAlgorithms = false, .sidebarArray = false, .cardFigures = true };

[[nodiscard]] constexpr const Distribution& distributionFor(bool compact, bool sidebarOpen)
{
    return !compact && sidebarOpen ? kSidebar : kRailOnly;
}

} // namespace Sortly::ui::layout
