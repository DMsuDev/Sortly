// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/ChartSettings.hpp"

namespace Sortly::ui {

/// @brief Width drawViewSelector() takes.
/// @param labelled Whether the views are named beside their icons.
[[nodiscard]] float viewSelectorWidth(bool labelled, float height);

/// @brief Bars, lines or heatmap, as one control @p height tall at the cursor.
void drawViewSelector(ChartSettings& chart, bool labelled, float height);

} // namespace Sortly::ui
