// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Animation/ArrayReveal.hpp"
#include "Sortly/Animation/BarMotion.hpp"
#include "Sortly/Animation/StateFade.hpp"
#include "Sortly/SortTypes.hpp"

#include <array>
#include <cstddef>
#include <span>
#include <vector>

namespace Sortly {

/// @brief "Draw one of every N elements" choices.
inline constexpr std::array kDownsampleFactors = { 1, 2, 4, 8, 16 };

/// @brief Downsampling never leaves fewer elements on screen than this.
inline constexpr int kMinDrawnElements = 16;

/// @brief The largest factor up to @p chosen that still draws enough of @p count elements. The chosen
/// one is kept by the caller, so it applies again once the array grows.
[[nodiscard]] int effectiveDownsample(int chosen, std::size_t count);

/// @brief One element as a chart draws it.
struct ChartElement
{
    std::size_t  slot  = 0;    ///< Its position in the data.
    float        x     = 0.0f; ///< Among the drawn ones: 0, 1, 2... and in between while a bar slides.
    float        value = 0.0f;
    StateWeights weights{};
    float        glow  = 0.0f; ///< How much of the cursor of an ArrayReveal is on it.
};

/// @brief Fills @p out with one of every @p step elements: the one of the group the algorithm used last,
/// or the first one. A group is highlighted if any of its members is, while the rest of its color comes
/// from the element drawn.
/// @param motion Smoothed values; nullptr shows the data at rest.
/// @param fade   State colors; nullptr leaves everything idle.
/// @param slide  Elements follow their bar sideways. Only used with a step of 1.
void collectElements(std::span<const SortValue> data, const BarMotion* motion, const StateFade* fade,
                     int step, bool slide, std::vector<ChartElement>& out);

/// @brief The same for the elements a pass has on screen: the first of every group, lit by whichever
/// member is closest to the cursor.
void collectElements(const ArrayReveal& reveal, int step, std::vector<ChartElement>& out);

} // namespace Sortly
