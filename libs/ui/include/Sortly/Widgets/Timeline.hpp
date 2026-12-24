// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/RunController.hpp"
#include "Sortly/RunSettings.hpp"
#include "Sortly/UiState.hpp"

#include <imgui.h>

#include <cstddef>

namespace Sortly::ui {

/// @brief Drives every run at once, like the controls of a video player: a bar to click or drag
/// to any step, with a mark where each algorithm ends, then the buttons and the speed.
class Timeline
{
public:
    /// @return Height draw() takes in @p width, with room for a legend @p legendWidth wide.
    [[nodiscard]] static float height(float width, float legendWidth);

    /// @return Width of the bar in @p width; the rest is for the counter of @p steps.
    [[nodiscard]] static float barWidth(float width, std::size_t steps);

    /// @brief Draws it at the cursor. The legend is the caller's to draw, at the returned position.
    ImVec2 draw(const RunController& run, RunSettings& settings, UiState& state, float width, float legendWidth);

private:
    void drawBar(const RunController& run, const RunSettings& settings, UiState& state, float width);

    std::size_t m_Sought = 0;     // The last step asked for while dragging.
    bool        m_Resume = false; // Whether it was playing when the drag started.
};

} // namespace Sortly::ui
