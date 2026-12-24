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
    { .region = Region::Left, .width = 260.0f, .minWidth = 210.0f },
    { .region = Region::Fill },
    { .region = Region::Right, .width = 300.0f },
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

TEST(LayoutSolverTest, AColumnWithAMinimumNarrowsBeforeTheWindowTurnsCompact)
{
    const auto full   = solve(1160.0f, 900.0f);
    const auto middle = solve(1030.0f, 900.0f);
    const auto narrow = solve(901.0f, 900.0f);

    EXPECT_FLOAT_EQ(full[kLeft].w, 260.0f);
    EXPECT_FLOAT_EQ(middle[kLeft].w, 235.0f);
    EXPECT_NEAR(narrow[kLeft].w, 210.0f, 0.2f);
    EXPECT_FLOAT_EQ(narrow[kRight].w, 300.0f); // It has no minimum, so its width is fixed.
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

TEST(LayoutSolverTest, PreviewGivesEverythingUnderAOneRowHeaderToTheFillPanel)
{
    const auto layout = solveLayout(kPanels, { .width = 1440.0f, .height = 900.0f, .preview = true });

    ASSERT_EQ(layout.panels.size(), kPanels.size());
    expectRect(layout.panels[kTop], 0.0f, 0.0f, 1440.0f, 56.0f);
    expectRect(layout.panels[kFill], 8.0f, 64.0f, 1424.0f, 828.0f);
    EXPECT_FLOAT_EQ(layout.panels[kLeft].w, 0.0f); // Empty: not shown.
    EXPECT_FLOAT_EQ(layout.panels[kRight].w, 0.0f);
    EXPECT_FLOAT_EQ(layout.tabBar.w, 0.0f);
}

TEST(LayoutSolverTest, PreviewHidesTheTabBarOfACompactWindow)
{
    const auto layout = solveLayout(kPanels, { .width = 390.0f, .height = 700.0f, .preview = true, .tab = 2 });

    ASSERT_EQ(layout.panels.size(), kPanels.size());
    expectRect(layout.panels[kFill], 8.0f, 64.0f, 374.0f, 628.0f);
    EXPECT_FLOAT_EQ(layout.panels[kRight].w, 0.0f);
    EXPECT_FLOAT_EQ(layout.tabBar.w, 0.0f);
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

TEST(LayoutSolverTest, AColumnPacksOnlyAsMuchAsItNeedsToFit)
{
    EXPECT_FLOAT_EQ(packingToFit(500.0f, 600.0f, 100.0f), 0.0f);
    EXPECT_FLOAT_EQ(packingToFit(600.0f, 600.0f, 100.0f), 0.0f);
    EXPECT_FLOAT_EQ(packingToFit(625.0f, 600.0f, 100.0f), 0.25f);
    EXPECT_FLOAT_EQ(packingToFit(900.0f, 600.0f, 100.0f), 1.0f); // It scrolls for the rest.
    EXPECT_FLOAT_EQ(packingToFit(900.0f, 600.0f, 0.0f), 0.0f);
}

} // namespace
