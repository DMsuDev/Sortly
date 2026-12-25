// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>

namespace Sortly::ui::layout {

/// @brief How much of the playback bar fits.
enum class DockMode : std::uint8_t
{
    Full,    ///< Everything in one row.
    Folded,  ///< One row, with speed and size behind a button.
    TwoRows, ///< The timeline above, the buttons below; speed and size stay folded.
};

/// @brief What each one-row mode takes besides the timeline itself.
struct DockWidths
{
    float full   = 0.0f;
    float folded = 0.0f;
};

/// @brief Design pixels. A shorter timeline is too hard to aim at.
inline constexpr float kDockBarMinWidth = 160.0f;

/// @return The fullest mode that leaves @p barMinWidth for the timeline. All in the same unit.
[[nodiscard]] DockMode dockMode(float width, const DockWidths& widths, float barMinWidth);

} // namespace Sortly::ui::layout
