// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/LayoutSolver.hpp"

#include <gtest/gtest.h>

#include <array>

namespace {

using namespace Sortly::ui::layout;

enum : std::size_t { kTop, kRail, kFill, kBottom };

constexpr auto kPanels = std::to_array<PanelSpec>({
    { .region = Region::Top, .size = 54.0f },
    { .region = Region::Rail, .size = 86.0f },
    { .region = Region::Fill },
    { .region = Region::Bottom, .size = 52.0f },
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
    expectRect(rects[kTop], 0.0f, 0.0f, 1440.0f, 54.0f);
}

TEST(LayoutSolverTest, TheRailRunsDownTheWholeLeftEdge)
{
    const auto rects = solve(1440.0f, 900.0f);

    expectRect(rects[kRail], 0.0f, 54.0f, 86.0f, 846.0f);
    expectRect(rects[kFill], 98.0f, 66.0f, 1330.0f, 756.0f);
}

TEST(LayoutSolverTest, TheBottomPanelStartsAfterTheRail)
{
    const auto rects = solve(1440.0f, 900.0f);

    expectRect(rects[kBottom], 98.0f, 836.0f, 1330.0f, 52.0f);
}

TEST(LayoutSolverTest, PositionsScaleWithTheDisplay)
{
    const auto one = solve(1440.0f, 900.0f);
    const auto two = solve(2880.0f, 1800.0f, 2.0f);

    ASSERT_EQ(two.size(), kPanels.size());
    for (std::size_t i = 0; i < two.size(); ++i)
        expectRect(two[i], one[i].x * 2.0f, one[i].y * 2.0f, one[i].w * 2.0f, one[i].h * 2.0f);
}

TEST(LayoutSolverTest, ACompactWindowHasNoRail)
{
    const auto layout = solveLayout(kPanels, { .width = 390.0f, .height = 700.0f });

    EXPECT_TRUE(layout.compact);
    expectRect(layout.panels[kTop], 0.0f, 0.0f, 390.0f, 54.0f);
    EXPECT_FLOAT_EQ(layout.panels[kRail].w, 0.0f); // Empty: not shown.
    expectRect(layout.panels[kBottom], 8.0f, 640.0f, 374.0f, 52.0f);
    expectRect(layout.panels[kFill], 8.0f, 62.0f, 374.0f, 570.0f);
}

TEST(LayoutSolverTest, TinyWindowKeepsPositiveSizes)
{
    const auto layout = solveLayout(kPanels, { .width = 50.0f, .height = 50.0f });

    ASSERT_EQ(layout.panels.size(), kPanels.size());
    for (const Rect& rect : { layout.panels[kTop], layout.panels[kFill], layout.panels[kBottom] })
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

    EXPECT_TRUE(compact(900.0f, 900.0f));
    EXPECT_FALSE(compact(901.0f, 900.0f));
    EXPECT_TRUE(compact(1400.0f, 499.0f));
    EXPECT_FALSE(compact(1400.0f, 500.0f));
    EXPECT_TRUE(compact(1800.0f, 1800.0f, 2.0f)); // Design pixels, not screen pixels.
}

TEST(LayoutSolverTest, DefaultWindowOnAScaledDisplayIsNotCompact)
{
    // What the default window gets on a 1920x1080 display with a taskbar.
    for (const float scale : { 1.25f, 1.5f })
        EXPECT_FALSE(solveLayout(kPanels, { .width = 1469.0f, .height = 918.0f, .scale = scale }).compact) << scale;
}

TEST(LayoutSolverTest, CardsShareARowOnlyWhileTheirTitlesFit)
{
    EXPECT_FALSE(cardsFitInPairs(341.0f, 1.0f));
    EXPECT_TRUE(cardsFitInPairs(342.0f, 1.0f));
    EXPECT_FALSE(cardsFitInPairs(600.0f, 2.0f)); // Design pixels, not screen pixels.
}

TEST(LayoutSolverTest, CompactCardsPairUpWhileBothStayReadable)
{
    EXPECT_EQ(compactCardsPerRow(374.0f, 4, 1.0f), 1u);
    EXPECT_EQ(compactCardsPerRow(571.0f, 4, 1.0f), 1u);
    EXPECT_EQ(compactCardsPerRow(572.0f, 4, 1.0f), 2u);
    EXPECT_EQ(compactCardsPerRow(800.0f, 1, 1.0f), 1u);
    EXPECT_EQ(compactCardsPerRow(1000.0f, 4, 2.0f), 1u); // Design pixels, not screen pixels.
}

// With the side column, which the other tests leave out.
constexpr auto kWithColumn = std::to_array<PanelSpec>({
    { .region = Region::Top, .size = 54.0f },
    { .region = Region::Rail, .size = 86.0f },
    { .region = Region::Fill },
    { .region = Region::Bottom, .size = 52.0f },
    { .region = Region::Left, .size = 248.0f },
});
constexpr std::size_t kColumn = 4;

TEST(LayoutSolverTest, TheSideColumnStandsBetweenTheRailAndTheCharts)
{
    const auto rects = solveLayout(kWithColumn, { .width = 1440.0f, .height = 900.0f }).panels;

    expectRect(rects[kColumn], 98.0f, 66.0f, 248.0f, 756.0f);
    expectRect(rects[kFill], 358.0f, 66.0f, 1070.0f, 756.0f);
}

TEST(LayoutSolverTest, WithoutTheSideColumnTheChartsTakeItsRoom)
{
    const auto rects = solveLayout(kWithColumn, { .width = 1440.0f, .height = 900.0f, .sidebar = false }).panels;

    EXPECT_FLOAT_EQ(rects[kColumn].w, 0.0f);
    expectRect(rects[kFill], 98.0f, 66.0f, 1330.0f, 756.0f);
}

TEST(LayoutSolverTest, ACompactWindowHasNoSideColumn)
{
    const auto rects = solveLayout(kWithColumn, { .width = 390.0f, .height = 700.0f }).panels;

    EXPECT_FLOAT_EQ(rects[kColumn].w, 0.0f);
    EXPECT_FLOAT_EQ(rects[kFill].x, 8.0f);
}

} // namespace

TEST(LayoutSolverTest, FiguresWrapWhereACardIsTooNarrowForARow)
{
    EXPECT_EQ(figureColumns(280.0f, 1.0f), 5u);
    EXPECT_EQ(figureColumns(279.0f, 1.0f), 3u);
    EXPECT_EQ(figureColumns(559.0f, 2.0f), 3u);
    EXPECT_EQ(figureColumns(560.0f, 2.0f), 5u);
}
