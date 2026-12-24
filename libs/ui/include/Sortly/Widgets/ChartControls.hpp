// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/ChartSettings.hpp"

namespace Sortly::ui {

/// @brief Width the chart controls take on their line.
/// @param labelled Whether the views are named beside their icons.
[[nodiscard]] float chartControlsWidth(bool labelled);

/// @brief A selector of the view and a button that opens its options, drawn at the cursor.
void drawChartControls(ChartSettings& chart, bool labelled);

} // namespace Sortly::ui
