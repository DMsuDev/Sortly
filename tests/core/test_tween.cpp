// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Animation/Tween.hpp"

#include <gtest/gtest.h>

using namespace Sortly::animation;

TEST(TweenTest, ReachesItsTargetOnTime)
{
    Tween tween;
    tween.start(10.0f, 0.2f);

    const float halfway = tween.update(0.1f);
    EXPECT_GT(halfway, 0.0f);
    EXPECT_LT(halfway, 10.0f);
    EXPECT_FALSE(tween.done());

    EXPECT_FLOAT_EQ(tween.update(0.1f), 10.0f);
    EXPECT_TRUE(tween.done());
}

TEST(TweenTest, RetargetingHalfwayDoesNotJump)
{
    Tween tween;
    tween.start(10.0f, 0.2f);
    const float before = tween.update(0.1f);

    tween.start(0.0f, 0.2f);

    EXPECT_FLOAT_EQ(tween.value(), before);
    EXPECT_FLOAT_EQ(tween.target(), 0.0f);
    EXPECT_LT(tween.update(0.05f), before);
}

TEST(TweenTest, ZeroSecondsJumps)
{
    Tween tween;
    tween.start(5.0f, 0.0f);

    EXPECT_FLOAT_EQ(tween.value(), 5.0f);
    EXPECT_TRUE(tween.done());
}
