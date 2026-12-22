// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/RunController.hpp"
#include "Sortly/RunSettings.hpp"
#include "Sortly/UiState.hpp"

namespace Sortly::ui {

/// @brief Start / Pause / Stop, step buttons and "Reset all". Every button acts on all the
/// runs at once.
/// @param settings Used to rebuild the runs on "Reset all" and to know whether Start is allowed.
void drawPlaybackControls(const RunController& run, const RunSettings& settings, UiState& state);

/// @brief The same buttons in one row, for when the settings column is not on screen.
/// Back, Next and Reset show only their icon. Drawn at the cursor.
/// @param width Room for the whole row, in screen pixels.
void drawPlaybackStrip(const RunController& run, const RunSettings& settings, UiState& state, float width);

} // namespace Sortly::ui
