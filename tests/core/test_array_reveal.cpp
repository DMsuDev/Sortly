// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Animation/ArrayReveal.hpp"

#include <gtest/gtest.h>

#include <numeric>
#include <vector>

using namespace Sortly;

namespace {

std::vector<float> ascending(std::size_t count)
{
    std::vector<float> values(count);
    std::iota(values.begin(), values.end(), 1.0f);
    return values;
}

std::vector<float> descending(std::size_t count)
{
    std::vector<float> values = ascending(count);
    return { values.rbegin(), values.rend() };
}

} // namespace

TEST(ArrayRevealTest, AnAppearanceStartsWithOneElementAndEndsWithAll)
{
    ArrayReveal reveal;
    reveal.start({}, ascending(64));

    ASSERT_TRUE(reveal.active());
    EXPECT_EQ(reveal.size(), 64u);
    EXPECT_FLOAT_EQ(reveal.shown(), 1.0f);
    EXPECT_EQ(reveal.cursor(), 0u);

    reveal.update(10.0f); // A very long frame must not leave it halfway.
    EXPECT_FALSE(reveal.active());
    EXPECT_FALSE(reveal.cursor().has_value());
    EXPECT_FLOAT_EQ(reveal.shown(), 64.0f);
    for (std::size_t slot = 0; slot < 64; ++slot)
        EXPECT_FLOAT_EQ(reveal.value(slot), static_cast<float>(slot + 1));
}

TEST(ArrayRevealTest, TheCursorCrossesFromLeftToRightReplacingTheValues)
{
    ArrayReveal reveal;
    reveal.start(descending(64), ascending(64));
    reveal.update(revealSeconds(64) * 0.5f);

    ASSERT_TRUE(reveal.cursor().has_value());
    EXPECT_GT(*reveal.cursor(), 16u);
    EXPECT_LT(*reveal.cursor(), 48u);
    EXPECT_FLOAT_EQ(reveal.shown(), 64.0f); // Nothing enters or leaves on a shuffle.
    EXPECT_FLOAT_EQ(reveal.value(0), 1.0f);
    EXPECT_FLOAT_EQ(reveal.value(63), 1.0f); // Still the old last value.
    EXPECT_FLOAT_EQ(reveal.value(62), 2.0f);
}

TEST(ArrayRevealTest, AnElementGrowsFromTheBaseAndItsGlowTrailsTheCursor)
{
    ArrayReveal reveal;
    reveal.start({}, std::vector<float>(64, 10.0f));
    reveal.update(revealSeconds(64) * 0.25f);

    const std::size_t at = reveal.cursor().value();
    EXPECT_LT(reveal.value(at), 10.0f);
    EXPECT_GT(reveal.glow(at), 0.5f);
    EXPECT_GT(reveal.glow(at - 1), 0.0f);
    EXPECT_LT(reveal.glow(at - 1), reveal.glow(at));
    EXPECT_FLOAT_EQ(reveal.value(0), 10.0f);
    EXPECT_FLOAT_EQ(reveal.glow(0), 0.0f);
    EXPECT_FLOAT_EQ(reveal.glow(at + 1), 0.0f);
    EXPECT_FLOAT_EQ(reveal.top(), 10.0f); // The scale does not move while bars grow into it.
}

TEST(ArrayRevealTest, TheSameDataOrNoDataDoesNotAnimate)
{
    ArrayReveal reveal;
    reveal.start(ascending(16), ascending(16));
    EXPECT_FALSE(reveal.active());
    EXPECT_FLOAT_EQ(reveal.value(3), 4.0f);
    EXPECT_FLOAT_EQ(reveal.glow(0), 0.0f);

    reveal.start(ascending(16), {});
    EXPECT_FALSE(reveal.active());
    EXPECT_FLOAT_EQ(reveal.shown(), 0.0f);
}

TEST(ArrayRevealTest, FinishingShowsTheFinalData)
{
    ArrayReveal reveal;
    reveal.start(descending(32), ascending(32));
    reveal.finish();

    EXPECT_FALSE(reveal.active());
    EXPECT_FLOAT_EQ(reveal.value(31), 32.0f);
    EXPECT_FLOAT_EQ(reveal.glow(31), 0.0f);
}

TEST(ArrayRevealTest, LastsTwelveMillisecondsPerElementWithinLimits)
{
    EXPECT_FLOAT_EQ(revealSeconds(16), 0.5f);
    EXPECT_FLOAT_EQ(revealSeconds(64), 0.768f);
    EXPECT_FLOAT_EQ(revealSeconds(1024), 1.2f);
}
