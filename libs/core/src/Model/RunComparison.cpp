// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Model/RunComparison.hpp"

#include <algorithm>
#include <utility>

namespace Sortly {

std::vector<RunStats> runStats(std::span<const Run> runs)
{
    std::vector<RunStats> stats;
    stats.reserve(runs.size());
    for (const Run& run : runs)
        stats.push_back(run.ready() ? RunStats(run.session->getStatistics()) : std::nullopt);
    return stats;
}

std::optional<double> bestValue(std::span<const RunStats> runs, Metric metric)
{
    std::optional<double> best;
    for (const RunStats& stats : runs)
    {
        if (!stats)
            continue;

        const double value = metricValue(*stats, metric);
        if (!best || value < *best)
            best = value;
    }
    return best;
}

bool isBest(std::span<const RunStats> runs, std::size_t index, Metric metric)
{
    if (index >= runs.size())
        return false;

    const RunStats&             stats = runs[index];
    const std::optional<double> best  = bestValue(runs, metric);
    return stats && best && metricValue(*stats, metric) <= *best;
}

std::optional<MetricWinner> findWinner(std::span<const RunStats> runs)
{
    const bool everyRunHasStats = std::ranges::all_of(runs, [](const RunStats& stats) { return stats.has_value(); });
    if (runs.size() < 2 || !everyRunHasStats)
        return std::nullopt;

    std::vector<std::vector<Metric>> wins(runs.size());
    for (const Metric metric : kMetrics)
        for (std::size_t i = 0; i < runs.size(); ++i)
            if (isBest(runs, i, metric))
                wins[i].push_back(metric);

    MetricWinner winner;
    std::size_t top = wins[0].size();
    for (std::size_t i = 1; i < runs.size(); ++i)
    {
        if (wins[i].size() > top)
        {
            top = wins[i].size();
            winner.index = i;
            winner.tie = false;
        }
        else if (wins[i].size() == top)
        {
            winner.tie = true;
        }
    }

    winner.wins = std::move(wins[winner.index]);
    return winner;
}

} // namespace Sortly
