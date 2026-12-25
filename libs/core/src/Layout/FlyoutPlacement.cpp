// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/FlyoutPlacement.hpp"

#include <algorithm>

namespace Sortly::ui::layout {

namespace {

constexpr float kSheetHeight = 0.82f; // Of the room: the rest stays visible above a sheet.

} // namespace

Rect placeFlyout(const FlyoutInput& input)
{
    const Rect& bounds = input.bounds;
    const bool  sheet  = input.side == FlyoutSide::Bottom;

    Rect rect;
    rect.w = sheet ? bounds.w : std::min(input.width, bounds.w);
    rect.h = std::min(input.content, sheet ? bounds.h * kSheetHeight : bounds.h);
    rect.x = input.side == FlyoutSide::Up ? bounds.x + bounds.w - rect.w : bounds.x;

    // A window beside the rail hangs from the top, or stands on the bottom for an icon down there.
    const bool fromTop = input.side == FlyoutSide::Left && input.anchorY <= bounds.y + bounds.h * 0.5f;
    rect.y             = fromTop ? bounds.y : bounds.y + bounds.h - rect.h;
    return rect;
}

} // namespace Sortly::ui::layout
