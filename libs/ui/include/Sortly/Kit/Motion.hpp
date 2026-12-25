// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <imgui.h>

namespace Sortly::ui {

/// @brief Turns the interface animations on or off. Set it once per frame.
void setMotion(bool enabled);

/// @return How far the item @p id is into its hover look: 0 to 1, taking 120 ms either way.
/// Call it once per frame from the window that owns the item.
[[nodiscard]] float hoverProgress(ImGuiID id, bool hovered);

} // namespace Sortly::ui
