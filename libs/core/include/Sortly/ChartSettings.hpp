// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

namespace Sortly {

/// @brief Ways of drawing the same array.
enum class ChartView
{
    Bars,
    Lines,
    Heatmap,
};

/// @brief How the charts look. It does not change what the algorithms do, so changing it never
/// rebuilds the runs.
struct ChartSettings
{
    ChartView view        = ChartView::Bars;
    bool      barGap      = true;  ///< Space between neighboring bars.
    bool      filledLines = false; ///< Cover the area under the line.
    bool      heatmapGap  = true;  ///< Space between neighboring cells.
    int       downsample  = 1;     ///< Draw one of every this many elements, in every view.
};

} // namespace Sortly
