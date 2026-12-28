// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Model/Metric.hpp"
#include "Sortly/Model/Run.hpp"

#include <optional>
#include <span>
#include <vector>

namespace Sortly {

/// @brief Statistics of one run, or nullopt while it has no final ones yet.
using RunStats = std::optional<SortStatistics>;

struct MetricWinner
{
    std::size_t         index = 0;   // The run that is best in most metrics (the first one on a tie).
    std::vector<Metric> wins;        // The metrics where it reached the best value.
    bool                tie = false; // Another run is best in as many metrics.
};

/// @brief The statistics of each run, in order: nullopt for one that is not ready.
[[nodiscard]] std::vector<RunStats> runStats(std::span<const Run> runs);

/// @brief Lowest value of a metric among the runs that have statistics.
[[nodiscard]] std::optional<double> bestValue(std::span<const RunStats> runs, Metric metric);

/// @brief True if run @p index has statistics and reached the lowest value of @p metric.
/// Equal values count for everyone who reached them.
/// @param runs The runs to compare.
/// @param index The index of the run to check.
/// @param metric The metric to check.
[[nodiscard]] bool isBest(std::span<const RunStats> runs, std::size_t index, Metric metric);

/// @brief The run that is best in the most metrics, considering each metric separately.
/// @return nullopt unless there are at least two runs and every one has statistics.
[[nodiscard]] std::optional<MetricWinner> findWinner(std::span<const RunStats> runs);

} // namespace Sortly
