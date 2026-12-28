// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/Distribution.hpp"

#include <gtest/gtest.h>

using namespace Sortly::ui::layout;

TEST(DistributionTest, OnlyAWideWindowWithTheColumnOpenUsesIt)
{
    EXPECT_TRUE(distributionFor(false, true).sidebarAlgorithms);
    EXPECT_TRUE(distributionFor(false, true).sidebarArray);
    EXPECT_FALSE(distributionFor(false, false).sidebarAlgorithms);
    EXPECT_FALSE(distributionFor(true, true).sidebarArray);
    EXPECT_TRUE(distributionFor(true, false).cardFigures);
}
