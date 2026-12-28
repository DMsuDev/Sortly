// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

/// Sizes of the workspace, in design pixels: change them here to reshape it.
namespace Sortly::ui::layout {

inline constexpr float kTopBarHeight      = 54.0f; ///< Brand, view selector and window buttons.
inline constexpr float kRailWidth         = 82.0f; ///< Card of section buttons.
inline constexpr float kSidebarWidth      = 248.0f; ///< Side column of algorithms and array size.
inline constexpr float kToolHeaderHeight  = 32.0f; ///< Header of a window apart from the workspace.
inline constexpr float kHeaderShade       = 0.55f; ///< Opacity of the darkening behind that header.
inline constexpr float kWindowButtonWidth = 44.0f; ///< Minimize, maximize and close.

inline constexpr float kPanelGap      = 14.0f; ///< Between the charts and the playback bar.
inline constexpr float kContentMargin = 12.0f; ///< Between the window edges, the rail and the panels.
inline constexpr float kCardGap       = 12.0f; ///< Between run cards in a row.
inline constexpr float kCardMinWidth  = 165.0f; ///< Narrower than this, the title of a card does not fit.
inline constexpr float kFigureMinWidth = 56.0f; ///< Room for one statistic of a card.

// A window this narrow or short is compact: no rail, and a menu in the top bar instead.
inline constexpr float kCompactMaxWidth     = 900.0f; ///< Compact at this width or less: phones and upright tablets.
inline constexpr float kCompactMaxHeight    = 500.0f; ///< Compact below this height.
inline constexpr float kCompactMargin       = 8.0f;
inline constexpr float kCompactCardMinWidth = 280.0f; ///< Two cards share a row only if both get this.

} // namespace Sortly::ui::layout
