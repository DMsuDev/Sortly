// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Menu/Sections.hpp"

#include <gtest/gtest.h>

#include <algorithm>

using namespace Sortly::ui;

TEST(SectionsTest, EverySectionHasALabelAndAnIcon)
{
    ASSERT_EQ(sections().size(), 6u);
    for (const SectionInfo& section : sections())
    {
        EXPECT_STRNE(section.label, "");
        EXPECT_STRNE(section.icon, "");
        EXPECT_EQ(findSection(section.id), &section);
    }
    EXPECT_EQ(findSection(Section::None), nullptr);
    EXPECT_EQ(findSection(Section::Menu), nullptr);
    EXPECT_EQ(findSection(Section::Playback), nullptr);
}

TEST(SectionsTest, ToolsComeAfterTheRest)
{
    EXPECT_TRUE(std::ranges::is_sorted(sections(), {}, &SectionInfo::tool));
    EXPECT_FALSE(sections().front().tool);
    EXPECT_TRUE(sections().back().tool);
}

TEST(SectionsTest, AllFitInANormalWindow)
{
    EXPECT_EQ(fitRail(626.0f, 3), 3u);
}

TEST(SectionsTest, TheRestGoBehindMore)
{
    EXPECT_EQ(fitRail(626.0f, 16), 8u); // Nine buttons fit; "More" takes one.
}

TEST(SectionsTest, ATinyRailHoldsOnlyMore)
{
    EXPECT_EQ(fitRail(40.0f, 3), 0u);
}
