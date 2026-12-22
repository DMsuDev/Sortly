// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/RunSettings.hpp"
#include "Sortly/UiState.hpp"

#include <string_view>

namespace Sortly {

/// @brief Draws the settings, keyboard shortcuts and about windows that are open in @p state.
/// @param canFullscreen False leaves the fullscreen key out of the shortcut list.
/// @param system Operating system and architecture, which only the platform knows.
void drawToolWindows(RunSettings& settings, UiState& state, bool canFullscreen, std::string_view system);

} // namespace Sortly
