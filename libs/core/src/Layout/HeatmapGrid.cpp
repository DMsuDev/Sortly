// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/HeatmapGrid.hpp"

#include <algorithm>
#include <cmath>

namespace Sortly {

HeatmapGrid solveHeatmapGrid(std::size_t count, float width, float height)
{
    const std::size_t cells  = std::max<std::size_t>(count, 1);
    const float       aspect = (width > 0.0f && height > 0.0f) ? width / height : 1.0f;

    // Square cells: columns / rows == aspect, and columns * rows == cells.
    const auto ideal = static_cast<std::size_t>(std::lround(std::sqrt(static_cast<float>(cells) * aspect)));

    const std::size_t columns = std::clamp<std::size_t>(ideal, 1, cells);
    return { .columns = columns, .rows = (cells + columns - 1) / columns };
}

} // namespace Sortly
