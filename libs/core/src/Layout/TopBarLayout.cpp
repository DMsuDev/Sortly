// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/TopBarLayout.hpp"

namespace Sortly::ui::layout {

TopBarFit fitTopBar(float room, const TopBarWidths& widths, float gap)
{
    if (widths.fullscreenIcon > 0.0f)
    {
        if (widths.viewNames + gap + widths.fullscreenName <= room)
            return { .viewNames = true, .fullscreen = FullscreenButton::Named };
        if (widths.viewNames + gap + widths.fullscreenIcon <= room)
            return { .viewNames = true, .fullscreen = FullscreenButton::Icon };
        if (widths.viewIcons + gap + widths.fullscreenIcon <= room)
            return { .viewNames = false, .fullscreen = FullscreenButton::Icon };
    }
    return { .viewNames = widths.viewNames <= room, .fullscreen = FullscreenButton::Hidden };
}

} // namespace Sortly::ui::layout
