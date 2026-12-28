// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/Distribution.hpp"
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

TEST(SectionsTest, TheSideColumnTakesAlgorithmsOffTheList)
{
    EXPECT_EQ(sections(layout::kSidebar).size(), 5u);
    EXPECT_EQ(sections(layout::kSidebar).front().id, Section::Results);
    EXPECT_EQ(sections(layout::kRailOnly).front().id, Section::Algorithms);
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
    EXPECT_EQ(fitRail(626.0f, 16), 6u); // Seven buttons fit; "More" takes one.
}

TEST(SectionsTest, WithRoomForAllOfThemThereIsNoMore)
{
    EXPECT_EQ(fitRail(railHeight(4), 5), 5u);        // Five buttons are as tall as four and "More".
    EXPECT_EQ(fitRail(railHeight(4) - 1.0f, 5), 3u); // One short: "More" takes a place too.
}

TEST(SectionsTest, TheRailIsAsTallAsItsButtons)
{
    EXPECT_FLOAT_EQ(railHeight(0), 88.0f);  // "More" alone.
    EXPECT_FLOAT_EQ(railHeight(3), 329.0f); // Three sections, the divider and "More".
    for (std::size_t shown = 0; shown < 8; ++shown)
        EXPECT_EQ(fitRail(railHeight(shown), 16), shown);
}

TEST(SectionsTest, ATinyRailHoldsOnlyMore)
{
    EXPECT_EQ(fitRail(40.0f, 3), 0u);
}
