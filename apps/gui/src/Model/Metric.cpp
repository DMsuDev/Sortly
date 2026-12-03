// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Gui/Model/Metric.hpp"
#include "Sortly/Gui/Widgets/UiKit.hpp"

#include <iterator>
#include <utility>

namespace Sortly {

namespace {

/// @brief Metadata for each Metric, in enum order.
constexpr MetricInfo kInfo[] = {
    { .label="Comparisons", .shortLabel="Comparisons", .winLabel="Fewest comparisons",
      .unit=nullptr, .value=[](const SortStatistics& s) -> double { return static_cast<double>(s.comparisons); } },

    { .label="Swaps", .shortLabel="Swaps", .winLabel="Fewest swaps",
      .unit=nullptr, .value=[](const SortStatistics& s) -> double { return static_cast<double>(s.swaps); } },

    { .label="Reads", .shortLabel="Reads", .winLabel="Fewest reads",
      .unit=nullptr, .value=[](const SortStatistics& s) -> double { return static_cast<double>(s.reads); } },

    { .label="Writes", .shortLabel="Writes", .winLabel="Fewest writes",
      .unit=nullptr, .value=[](const SortStatistics& s) -> double { return static_cast<double>(s.writes); } },

    { .label="Compute time", .shortLabel="Time (ms)", .winLabel="Shortest compute time",
      .unit="ms", .value=[](const SortStatistics& s) -> double { return static_cast<double>(s.computeTimeMs); } },
};
static_assert(std::size(kInfo) == kMetrics.size(), "one MetricInfo per Metric, in enum order");

} // namespace Sortly::<anonymous namespace> (for kInfo array)

const MetricInfo& metricInfo(Metric metric)
{
    return kInfo[std::to_underlying(metric)];
}

double metricValue(const SortStatistics& stats, Metric metric)
{
    return metricInfo(metric).value(stats);
}

namespace ui {

std::string formatMetric(const SortStatistics& stats, Metric metric, bool withUnit)
{
    const MetricInfo& info = metricInfo(metric);
    const double value = info.value(stats);

    // If the metric has no unit, format it as a count
    if (!info.unit)
        return formatCount(static_cast<std::uint64_t>(value));

    // Format metric with two decimal places and optional unit
    char buffer[32];
    if (withUnit)
        std::snprintf(buffer, sizeof(buffer), "%.2f %s", value, info.unit);
    else
        std::snprintf(buffer, sizeof(buffer), "%.2f", value);
    return buffer;
}

} // namespace ui

} // namespace Sortly
