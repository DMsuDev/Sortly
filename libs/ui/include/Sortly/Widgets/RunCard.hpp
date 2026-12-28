// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/ChartSettings.hpp"
#include "Sortly/Model/RunComparison.hpp"
#include "Sortly/RunController.hpp"
#include "Sortly/Animation/RunVisuals.hpp"

#include <imgui.h>
#include <cstddef>
#include <span>
#include <string>

namespace Sortly::ui {

/// @brief The statistics a card shows: those of the whole comparison, to mark its best values.
struct CardFigures
{
    std::span<const RunStats> all;
    std::size_t               index = 0; ///< The run of this card.
};

/// @brief One algorithm's panel: its name, its state, its array plot and its statistics.
/// @param visual Optional visual data for the run; may be nullptr.
/// @param chart  How the plot looks.
/// @param figures Shown under the plot; nullptr for a card without them.
void drawRunCard(const Run& run, const RunVisual* visual, const ChartSettings& chart, const ImVec2& size,
                 const CardFigures* figures = nullptr);

/// @return The state a card shows, such as "Paused 45%" or "Sorted".
[[nodiscard]] std::string cardState(const Run& run, const RunVisual* visual);

/// @return Height the statistics take on a card of this width, the gap over them included.
[[nodiscard]] float cardFiguresHeight(float cardWidth);

/// @return Space a card spends around its plot, in screen pixels.
/// @param figuresHeight What cardFiguresHeight() gave, or 0 for a card without statistics.
[[nodiscard]] ImVec2 cardChrome(float figuresHeight = 0.0f);

/// @brief Tallest height a card of this width can use before its plot would grow taller than wide.
/// VisualizationPanel uses it to cap the card instead of leaving empty space below it.
[[nodiscard]] float maxUsefulCardHeight(float cardWidth, float figuresHeight = 0.0f);

} // namespace Sortly::ui
