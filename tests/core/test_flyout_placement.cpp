// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/FlyoutPlacement.hpp"

#include <gtest/gtest.h>

using namespace Sortly::ui::layout;

namespace {

constexpr Rect kBounds{ .x = 70.0f, .y = 66.0f, .w = 600.0f, .h = 500.0f };

Rect place(FlyoutSide side, float anchorY, float width, float content, const Rect& bounds = kBounds)
{
    return placeFlyout({ .side = side, .bounds = bounds, .anchorY = anchorY, .width = width, .content = content });
}

} // namespace

TEST(FlyoutPlacementTest, ALowIconOpensItsWindowFromTheBottom)
{
    const Rect high = place(FlyoutSide::Left, 100.0f, 312.0f, 200.0f);
    const Rect low  = place(FlyoutSide::Left, 540.0f, 312.0f, 200.0f);

    EXPECT_FLOAT_EQ(high.x, kBounds.x);
    EXPECT_FLOAT_EQ(high.y, kBounds.y);
    EXPECT_FLOAT_EQ(low.y + low.h, kBounds.y + kBounds.h);
    EXPECT_FLOAT_EQ(low.h, 200.0f);
}

TEST(FlyoutPlacementTest, UpEndsAtTheRightEdge)
{
    const Rect rect = place(FlyoutSide::Up, 0.0f, 300.0f, 100.0f);

    EXPECT_FLOAT_EQ(rect.x + rect.w, kBounds.x + kBounds.w);
    EXPECT_FLOAT_EQ(rect.y + rect.h, kBounds.y + kBounds.h);
}

TEST(FlyoutPlacementTest, BottomLeavesPartOfTheScreenVisible)
{
    const Rect phone{ .x = 0.0f, .y = 0.0f, .w = 400.0f, .h = 800.0f };

    const Rect rect = place(FlyoutSide::Bottom, 0.0f, 312.0f, 2000.0f, phone);

    EXPECT_FLOAT_EQ(rect.w, 400.0f);
    EXPECT_FLOAT_EQ(rect.h, 656.0f);
    EXPECT_FLOAT_EQ(rect.y, 144.0f);
}

TEST(FlyoutPlacementTest, TallContentNeverLeavesTheBounds)
{
    const Rect landscape{ .x = 0.0f, .y = 0.0f, .w = 800.0f, .h = 360.0f };

    for (const FlyoutSide side : { FlyoutSide::Left, FlyoutSide::Up, FlyoutSide::Bottom })
    {
        const Rect rect = place(side, 300.0f, 1000.0f, 1000.0f, landscape);
        EXPECT_GE(rect.x, 0.0f);
        EXPECT_GE(rect.y, 0.0f);
        EXPECT_LE(rect.x + rect.w, 800.0f);
        EXPECT_LE(rect.y + rect.h, 360.0f);
    }
}
