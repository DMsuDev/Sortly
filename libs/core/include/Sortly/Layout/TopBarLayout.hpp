// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>

namespace Sortly::ui::layout {

enum class FullscreenButton : std::uint8_t { Hidden, Icon, Named };

/// @brief What the controls of the top bar take with and without their names.
struct TopBarWidths
{
    float viewNames      = 0.0f; ///< View selector naming its views.
    float viewIcons      = 0.0f;
    float fullscreenName = 0.0f;
    float fullscreenIcon = 0.0f; ///< 0 where there is no fullscreen.
};

struct TopBarFit
{
    bool             viewNames  = false;
    FullscreenButton fullscreen = FullscreenButton::Hidden;
};

/// @brief What fits in @p room, giving up the fullscreen name first, then the view names and last
/// the fullscreen button. All in the same unit.
[[nodiscard]] TopBarFit fitTopBar(float room, const TopBarWidths& widths, float gap);

} // namespace Sortly::ui::layout
