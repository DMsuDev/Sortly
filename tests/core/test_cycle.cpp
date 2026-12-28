// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Model/Cycle.hpp"

#include <gtest/gtest.h>

#include <string>
#include <vector>

using Sortly::nextInCycle;

TEST(CycleTest, GivesTheNextNameAndWrapsAround)
{
    const std::vector<std::string> names{ "Dark", "Light", "Nord" };

    EXPECT_EQ(nextInCycle(names, "Dark"), "Light");
    EXPECT_EQ(nextInCycle(names, "Nord"), "Dark");
}

TEST(CycleTest, CopesWithAMissingNameAndShortLists)
{
    const std::vector<std::string> one{ "Dark" };

    EXPECT_EQ(nextInCycle(one, "Dark"), "Dark");
    EXPECT_EQ(nextInCycle(one, "Gone"), "Dark");
    EXPECT_EQ(nextInCycle({}, "Dark"), "");
}
