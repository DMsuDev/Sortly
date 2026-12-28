// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Model/RunComparison.hpp"
#include "Sortly/Model/Metric.hpp"

#include <gtest/gtest.h>
#include <array>
#include <string_view>
#include <vector>

using namespace Sortly;

TEST(RunComparisonTest, FindsClearWinnerAcrossMetrics)
{
    SortStatistics fast{};
    fast.comparisons   = 10;
    fast.swaps         = 5;
    fast.reads         = 20;
    fast.writes        = 10;
    fast.computeTimeMs = 0.10;

    SortStatistics slow{};
    slow.comparisons   = 100;
    slow.swaps         = 50;
    slow.reads         = 200;
    slow.writes        = 100;
    slow.computeTimeMs = 1.50;

    const std::vector<RunStats> runs = { slow, fast };
    const auto winner = findWinner(runs);

    ASSERT_TRUE(winner.has_value());
    EXPECT_EQ(winner->index, 1u);
    EXPECT_FALSE(winner->tie);
    EXPECT_EQ(winner->wins.size(), kMetrics.size());
}

TEST(RunComparisonTest, DetectsTieWhenMetricsAreEqual)
{
    SortStatistics stats{};
    stats.comparisons = 25;
    stats.swaps       = 10;

    const std::vector<RunStats> runs = { stats, stats };
    const auto winner = findWinner(runs);

    ASSERT_TRUE(winner.has_value());
    EXPECT_TRUE(winner->tie);
}

TEST(RunComparisonTest, ReturnsNulloptWhenIncompleteOrSingleRun)
{
    SortStatistics stats{};
    const std::vector<RunStats> single = { stats };
    EXPECT_FALSE(findWinner(single).has_value());

    const std::vector<RunStats> incomplete = { stats, std::nullopt };
    EXPECT_FALSE(findWinner(incomplete).has_value());
}

// Results is the only place that shows a duration, and its values carry no unit.
TEST(MetricTest, ADurationNamesItsUnitInTheLabel)
{
    for (const Metric metric : kMetrics)
    {
        const char* unit = metricInfo(metric).unit;
        if (unit != nullptr)
        {
            EXPECT_NE(std::string_view(metricLabel(metric)).find(unit), std::string_view::npos) << metricLabel(metric);
        }
    }
}

TEST(RunComparisonTest, ARunThatIsNotReadyHasNoStatistics)
{
    const std::array<Sortly::Run, 1> runs{};

    ASSERT_EQ(runStats(runs).size(), 1u);
    EXPECT_FALSE(runStats(runs)[0].has_value());
}
