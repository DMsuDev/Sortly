// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Model/Format.hpp"

#include <gtest/gtest.h>

using Sortly::ui::formatCount;
using Sortly::ui::formatShortCount;

TEST(FormatTest, SeparatesThousandsWithCommas)
{
    EXPECT_EQ(formatCount(0), "0");
    EXPECT_EQ(formatCount(999), "999");
    EXPECT_EQ(formatCount(1000), "1,000");
    EXPECT_EQ(formatCount(1234567), "1,234,567");
}

TEST(FormatTest, ShortensLargeCountsToThreeDigits)
{
    EXPECT_EQ(formatShortCount(999), "999");
    EXPECT_EQ(formatShortCount(9999), "9,999");
    EXPECT_EQ(formatShortCount(10'000), "10.0K");
    EXPECT_EQ(formatShortCount(523'586), "524K");
    EXPECT_EQ(formatShortCount(999'999), "1.00M");
    EXPECT_EQ(formatShortCount(1'558'494), "1.56M");
}
