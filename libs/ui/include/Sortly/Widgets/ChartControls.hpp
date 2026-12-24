// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/ChartSettings.hpp"

namespace Sortly::ui {

/// @brief Width the chart controls take on their line.
[[nodiscard]] float chartControlsWidth();

/// @brief A button that opens the options of the chart, drawn at the cursor.
void drawChartControls(ChartSettings& chart);

} // namespace Sortly::ui
