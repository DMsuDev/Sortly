// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Gui/SortTypes.hpp"

#include <array>
#include <string>

namespace Sortly
{
    /// @brief The measurements compared between algorithms. Lower is better for all of them.
    enum class Metric
    {
        Comparisons,
        Swaps,
        Reads,
        Writes,
        ComputeTime
    };

    inline constexpr std::array<Metric, 5> kMetrics = {
        Metric::Comparisons, Metric::Swaps, Metric::Reads, Metric::Writes, Metric::ComputeTime};

    /// @brief Everything known about a metric. Adding one = a Metric value, a kMetrics entry and one
    /// row in Metric.cpp.
    struct MetricInfo
    {
        const char* label;      // "Comparisons"
        const char* shortLabel; // For narrow places: "Time"
        const char* winLabel;   // Wording when an algorithm wins it: "Fewest comparisons"
        const char* unit;       // "ms" for durations; nullptr for plain counts
        double (*value)(const SortStatistics&);
    };

    [[nodiscard]] const MetricInfo& metricInfo(Metric metric);

    [[nodiscard]] inline const char* metricLabel(Metric metric)      { return metricInfo(metric).label; }
    [[nodiscard]] inline const char* metricShortLabel(Metric metric) { return metricInfo(metric).shortLabel; }
    [[nodiscard]] inline const char* metricWinLabel(Metric metric)   { return metricInfo(metric).winLabel; }

    [[nodiscard]] double metricValue(const SortStatistics& stats, Metric metric);

    namespace ui
    {
        /// @brief Display text: thousands-separated counts, durations with two decimals.
        /// @param withUnit Append the unit (" ms") to durations (tables put the unit in the row label).
        [[nodiscard]] std::string formatMetric(const SortStatistics& stats, Metric metric, bool withUnit = true);

    } // namespace ui

} // namespace Sortly
