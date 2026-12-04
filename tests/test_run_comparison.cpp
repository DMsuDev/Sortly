// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Gui/Model/RunComparison.hpp"

#include <gtest/gtest.h>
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
