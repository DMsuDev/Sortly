// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/ChartSettings.hpp"
#include "Sortly/RunController.hpp"
#include "Sortly/Animation/RunVisuals.hpp"

#include <imgui.h>
#include <string>

namespace Sortly::ui {

/// @brief One algorithm's panel: its name, its state and its array plot.
/// @param visual Optional visual data for the run; may be nullptr.
/// @param chart  How the plot looks.
void drawRunCard(const Run& run, const RunVisual* visual, const ChartSettings& chart, const ImVec2& size);

/// @return The state a card shows, such as "Paused 45%" or "Sorted".
[[nodiscard]] std::string cardState(const Run& run, const RunVisual* visual);

/// @return Space a card spends around its plot, in screen pixels.
[[nodiscard]] ImVec2 cardChrome();

/// @brief Tallest height a card of this width can use before its plot would grow taller than wide.
/// VisualizationPanel uses it to cap the card instead of leaving empty space below it.
[[nodiscard]] float maxUsefulCardHeight(float cardWidth);

} // namespace Sortly::ui
