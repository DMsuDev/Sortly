// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>

namespace Sortly {

struct HeatmapGrid
{
    std::size_t columns = 1;
    std::size_t rows    = 1;
};

/// @brief Columns and rows that hold @p count cells, as close to square as the area allows.
[[nodiscard]] HeatmapGrid solveHeatmapGrid(std::size_t count, float width, float height);

} // namespace Sortly
