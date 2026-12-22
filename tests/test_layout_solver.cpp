// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/LayoutSolver.hpp"

#include <gtest/gtest.h>

#include <array>

namespace {

using namespace Sortly::ui::layout;

enum : std::size_t { kTop, kLeft, kFill, kRight };

constexpr auto kPanels = std::to_array<PanelSpec>({
    { .region = Region::Top, .height = 90.0f, .compactHeight = 56.0f },
    { .region = Region::Left, .width = 260.0f },
    { .region = Region::Fill },
    { .region = Region::Right, .width = 300.0f, .height = 290.0f, .stackBelow = 1100.0f },
});

std::vector<Rect> solve(float width, float height, float scale = 1.0f)
{
    return solveLayout(kPanels, { .width = width, .height = height, .scale = scale }).panels;
}

void expectRect(const Rect& actual, float x, float y, float w, float h)
{
    EXPECT_FLOAT_EQ(actual.x, x);
    EXPECT_FLOAT_EQ(actual.y, y);
    EXPECT_FLOAT_EQ(actual.w, w);
    EXPECT_FLOAT_EQ(actual.h, h);
}

TEST(LayoutSolverTest, TopPanelTouchesTheWindowEdges)
{
    const auto rects = solve(1440.0f, 900.0f);

    ASSERT_EQ(rects.size(), kPanels.size());
    expectRect(rects[kTop], 0.0f, 0.0f, 1440.0f, 90.0f);
}

TEST(LayoutSolverTest, ColumnsLeaveTheRestToTheFillPanel)
{
    const auto rects = solve(1440.0f, 900.0f);

    ASSERT_EQ(rects.size(), kPanels.size());
    expectRect(rects[kLeft], 12.0f, 104.0f, 260.0f, 784.0f);
    expectRect(rects[kFill], 286.0f, 104.0f, 828.0f, 784.0f);
    expectRect(rects[kRight], 1128.0f, 104.0f, 300.0f, 784.0f);
}

TEST(LayoutSolverTest, RightPanelStacksUnderTheFillPanelBelowItsBreakpoint)
{
    const auto narrow = solve(1100.0f, 900.0f);
    const auto wide   = solve(1101.0f, 900.0f);

    ASSERT_EQ(narrow.size(), kPanels.size());
    expectRect(narrow[kRight], 286.0f, 598.0f, 802.0f, 290.0f);
    EXPECT_FLOAT_EQ(narrow[kLeft].h, 784.0f); // The other column keeps the whole height.
    expectRect(narrow[kFill], 286.0f, 104.0f, 802.0f, 480.0f);
    expectRect(wide[kRight], 789.0f, 104.0f, 300.0f, 784.0f);
}

TEST(LayoutSolverTest, StackedPanelNeverTakesMoreThan42PercentOfTheHeight)
{
    const auto rects = solve(1000.0f, 500.0f);

    ASSERT_EQ(rects.size(), kPanels.size());
    EXPECT_FLOAT_EQ(rects[kRight].h, 0.42f * 384.0f); // 500 - header 90 - gap 14 - margin 12.
}

TEST(LayoutSolverTest, PositionsScaleWithTheDisplay)
{
    const auto one = solve(1440.0f, 900.0f);
    const auto two = solve(2880.0f, 1800.0f, 2.0f);

    ASSERT_EQ(two.size(), kPanels.size());
    for (std::size_t i = 0; i < two.size(); ++i)
        expectRect(two[i], one[i].x * 2.0f, one[i].y * 2.0f, one[i].w * 2.0f, one[i].h * 2.0f);
}

TEST(LayoutSolverTest, TinyWindowKeepsPositiveSizes)
{
    const auto layout = solveLayout(kPanels, { .width = 50.0f, .height = 50.0f });

    ASSERT_EQ(layout.panels.size(), kPanels.size());
    for (const Rect& rect : { layout.panels[kTop], layout.panels[kLeft], layout.tabBar })
    {
        EXPECT_GT(rect.w, 0.0f);
        EXPECT_GT(rect.h, 0.0f);
    }
}

TEST(LayoutSolverTest, NarrowOrShortWindowsAreCompact)
{
    const auto compact = [](float width, float height, float scale = 1.0f) {
        return solveLayout(kPanels, { .width = width, .height = height, .scale = scale }).compact;
    };

    EXPECT_TRUE(compact(640.0f, 900.0f));
    EXPECT_FALSE(compact(641.0f, 900.0f));
    EXPECT_TRUE(compact(1000.0f, 499.0f));
    EXPECT_FALSE(compact(1000.0f, 500.0f));
    EXPECT_TRUE(compact(1280.0f, 1800.0f, 2.0f)); // Design pixels, not screen pixels.
}

TEST(LayoutSolverTest, CompactWindowShowsOnePanelAboveTheTabBar)
{
    const auto layout = solveLayout(kPanels, { .width = 390.0f, .height = 700.0f });

    ASSERT_EQ(layout.panels.size(), kPanels.size());
    expectRect(layout.panels[kTop], 0.0f, 0.0f, 390.0f, 56.0f);
    expectRect(layout.panels[kLeft], 8.0f, 64.0f, 374.0f, 566.0f); // The first panel that is not a bar.
    EXPECT_FLOAT_EQ(layout.panels[kFill].w, 0.0f);
    EXPECT_FLOAT_EQ(layout.panels[kRight].w, 0.0f);
    expectRect(layout.tabBar, 8.0f, 638.0f, 374.0f, 54.0f);
}

TEST(LayoutSolverTest, TheTabPicksTheCompactPanel)
{
    const auto third = solveLayout(kPanels, { .width = 390.0f, .height = 700.0f, .tab = 2 });
    const auto stale = solveLayout(kPanels, { .width = 390.0f, .height = 700.0f, .tab = 7 });

    EXPECT_GT(third.panels[kRight].w, 0.0f);
    EXPECT_FLOAT_EQ(third.panels[kLeft].w, 0.0f);
    EXPECT_GT(stale.panels[kLeft].w, 0.0f); // Out of range shows the first one.
}

TEST(LayoutSolverTest, WideWindowHasNoTabBar)
{
    const auto layout = solveLayout(kPanels, { .width = 1440.0f, .height = 900.0f, .tab = 2 });

    EXPECT_FALSE(layout.compact);
    EXPECT_FLOAT_EQ(layout.tabBar.w, 0.0f);
}

TEST(LayoutSolverTest, PreviewGivesTheColumnsToTheFillPanel)
{
    const auto rects = solveLayout(kPanels, { .width = 1000.0f, .height = 900.0f, .preview = true }).panels;

    ASSERT_EQ(rects.size(), kPanels.size());
    expectRect(rects[kTop], 0.0f, 0.0f, 1000.0f, 90.0f);
    expectRect(rects[kFill], 12.0f, 104.0f, 976.0f, 784.0f);
    EXPECT_FLOAT_EQ(rects[kLeft].w, 0.0f); // Empty: not shown.
    EXPECT_FLOAT_EQ(rects[kRight].w, 0.0f); // Also once it would be stacked.
}

} // namespace
