// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Gui/SortTypes.hpp"

#include <imgui.h>

#include <cstddef>
#include <span>

namespace Sortly { class BarMotion; }

namespace Sortly::ui {

/// @brief Visual state of the array being plotted.
struct ArrayPlotState
{
    const SortPlayback*          playback  = nullptr; // Active playback; nullptr draws plain unsorted bars.
    const BarMotion*             motion    = nullptr; // Animated bar positions; nullptr snaps to slots.
    std::span<const std::size_t> settledAt = {};      // Last mutating operation index per slot.
    float                        sweep     = 1.0f;    // 0..1 completion sweep fraction once sorted.
};

/// @brief Visual customization for the plot.
struct ArrayPlotStyle
{
    ImVec4 accentColor;         // Fill color for bars already in their final position.
    double barWidth   = 0.78;   // Relative bar width in (0, 1].
    int    guideLines = 5;      // Horizontal background reference lines.
};

/// @brief Semantic color associated with a sorting operation.
[[nodiscard]] ImVec4 operationColor(SortOperationType type);

/// @brief Renders a bar chart of the array with operation highlights and smooth motion.
void arrayPlot(const char* id, std::span<const SortValue> data, const ArrayPlotState& state,
               const ArrayPlotStyle& style, const ImVec2& size);

} // namespace Sortly::ui
