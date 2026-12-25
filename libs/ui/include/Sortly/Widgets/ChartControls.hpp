// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/ChartSettings.hpp"

namespace Sortly::ui {

/// @brief Design pixels its frame reaches past the selector on every side.
inline constexpr float kViewTrackPadding = 3.0f;

/// @brief Width drawViewSelector() takes.
/// @param labelled Whether the views are named beside their icons.
[[nodiscard]] float viewSelectorWidth(bool labelled, float height);

/// @brief Bars, lines or heatmap, as one control @p height tall at the cursor.
void drawViewSelector(ChartSettings& chart, bool labelled, float height);

} // namespace Sortly::ui
