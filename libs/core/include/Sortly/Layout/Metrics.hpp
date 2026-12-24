// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

/// Sizes of the workspace, in design pixels: change them here to reshape it.
namespace Sortly::ui::layout {

inline constexpr float kMenuRowHeight     = 32.0f; ///< Header row 1: menus and window buttons.
inline constexpr float kIdentityRowHeight = 58.0f; ///< Header row 2: brand, view selector, actions.
inline constexpr float kWindowButtonWidth = 44.0f; ///< Minimize, maximize and close.
inline constexpr float kMenuRowShade      = 0.55f; ///< Opacity of the darkening behind a window's header row.

inline constexpr float kPanelGap        = 14.0f;
inline constexpr float kContentMargin   = 12.0f; ///< Between the window edge and the panels.
inline constexpr float kCardGap         = 12.0f; ///< Between run cards in a row.
inline constexpr float kCardMinWidth    = 165.0f; ///< Narrower than this, the title of a card does not fit.
inline constexpr float kFullColumnsWidth = 1160.0f; ///< Narrower than this, columns with a minimum start to shrink.

// A window this narrow or short shows one panel at a time.
inline constexpr float kCompactMaxWidth  = 900.0f; ///< Compact at this width or less: phones and upright tablets.
inline constexpr float kCompactMaxHeight = 500.0f; ///< Compact below this height.
inline constexpr float kCompactMargin    = 8.0f;
inline constexpr float kCompactHeaderHeight = 56.0f; ///< Its header is a single row.
inline constexpr float kTabBarHeight     = 54.0f;
inline constexpr float kCompactCardMinWidth = 280.0f; ///< Two cards share a row only if both get this.

} // namespace Sortly::ui::layout
