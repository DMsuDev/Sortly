// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

/// Sizes of the workspace, in design pixels: change them here to reshape it.
namespace Sortly::ui::layout {

inline constexpr float kPanelGap        = 14.0f;
inline constexpr float kContentMargin   = 12.0f; ///< Between the window edge and the panels.
inline constexpr float kMaxStackedShare = 0.42f; ///< Of the free height, for a panel moved to the bottom.

} // namespace Sortly::ui::layout
