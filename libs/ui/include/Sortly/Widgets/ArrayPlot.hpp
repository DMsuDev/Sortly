// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/ChartSettings.hpp"
#include "Sortly/SortTypes.hpp"

#include <imgui.h>

#include <cstddef>
#include <span>

namespace Sortly {
class BarMotion;
class StateFade;
} // namespace Sortly

namespace Sortly::ui {

/// @brief Visual state of the array being plotted.
struct ArrayPlotState
{
    const BarMotion*             motion    = nullptr; // Animated bar positions; nullptr snaps to slots.
    const StateFade*             fade      = nullptr; // Color of each bar; nullptr draws them all idle.
};

/// @brief Visual customization for the plot.
struct ArrayPlotStyle
{
    ImVec4 accentColor;         // Fill color for bars already in their final position.
    ChartView view      = ChartView::Bars;
    double barWidth     = 0.78;  // Relative bar width in (0, 1].
    bool   filledLines  = false; // Cover the area under the line.
    int    guideLines   = 5;     // Horizontal background reference lines.
};

/// @brief Semantic color associated with a sorting operation.
[[nodiscard]] ImVec4 operationColor(SortOperationType type);

/// @brief Renders the array as bars or as a line, with operation highlights and smooth motion.
void arrayPlot(const char* id, std::span<const SortValue> data, const ArrayPlotState& state,
               const ArrayPlotStyle& style, const ImVec2& size);

} // namespace Sortly::ui
