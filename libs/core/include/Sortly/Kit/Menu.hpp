// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Menu/MenuModel.hpp"
#include "Sortly/UiState.hpp"

#include <span>

namespace Sortly::ui {

/// @brief Draws @p menus into the current menu bar and posts the chosen command to @p state.
/// Escape closes the open menu. Arrow keys keep driving playback.
void drawMenus(std::span<const Menu> menus, UiState& state);

} // namespace Sortly::ui
