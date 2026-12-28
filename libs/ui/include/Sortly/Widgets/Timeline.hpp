// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Layout/DockLayout.hpp"
#include "Sortly/RunController.hpp"
#include "Sortly/RunSettings.hpp"
#include "Sortly/UiState.hpp"

#include <cstddef>

namespace Sortly::ui {

/// @brief Drives every run at once, like the controls of a video player: a bar to click or drag
/// to any step, with a mark where each algorithm ends, between the buttons and the settings.
/// Short of width, speed and size fold behind a button, and then the bar takes a row of its own.
class Timeline
{
public:
    /// @brief Where the bar is, from the left edge of the timeline.
    struct Bar
    {
        float x     = 0.0f;
        float width = 0.0f;
    };

    /// @return What fits in @p width. On @p touch speed and size are always folded.
    /// @param withArray False where the array size and New array are shown elsewhere.
    [[nodiscard]] static layout::DockMode mode(float width, bool touch, bool withArray = true);

    /// @return Height draw() takes in @p width.
    [[nodiscard]] static float height(float width, bool touch, bool withArray = true);

    /// @return The bar in @p width, leaving room after it for the counter of @p steps.
    [[nodiscard]] static Bar bar(float width, std::size_t steps, bool touch, bool withArray = true);

    /// @brief Draws it at the cursor.
    void draw(const RunController& run, RunSettings& settings, UiState& state, float width, bool touch,
              bool withArray = true);

private:
    void drawBar(const RunController& run, const RunSettings& settings, UiState& state, float width, float height);

    std::size_t m_Sought = 0;     // The last step asked for while dragging.
    bool        m_Resume = false; // Whether it was playing when the drag started.
};

} // namespace Sortly::ui
