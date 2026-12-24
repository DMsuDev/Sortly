// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Animation/ArrayReveal.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

using namespace Sortly;

namespace {

std::vector<float> ascending(std::size_t count)
{
    std::vector<float> values(count);
    std::ranges::generate(values, [next = 0.0f] mutable { return ++next; });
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

    const std::size_t at = reveal.cursor().value_or(0);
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

TEST(ArrayRevealTest, GrowingSweepsRightAndTheViewOnlyWidens)
{
    ArrayReveal reveal;
    reveal.start(descending(16), ascending(64));
    EXPECT_FLOAT_EQ(reveal.shown(), 16.0f);
    EXPECT_FLOAT_EQ(reveal.value(0), 16.0f);

    float       shown  = reveal.shown();
    std::size_t cursor = 0;
    while (reveal.active())
    {
        EXPECT_GE(reveal.shown(), shown);
        shown = reveal.shown();
        if (const auto at = reveal.cursor())
        {
            EXPECT_GE(*at, cursor);
            cursor = *at;
        }
        for (std::size_t slot = 0; static_cast<float>(slot) < reveal.shown(); ++slot)
            EXPECT_LE(reveal.value(slot), reveal.top() + 0.001f) << slot;
        reveal.update(0.016f);
    }
    EXPECT_GT(cursor, 60u);
    EXPECT_FLOAT_EQ(reveal.shown(), 64.0f);
    EXPECT_FLOAT_EQ(reveal.value(63), 64.0f);
}

TEST(ArrayRevealTest, ShrinkingSweepsLeftAndTheViewOnlyNarrows)
{
    ArrayReveal reveal;
    reveal.start(descending(64), ascending(16));
    EXPECT_EQ(reveal.size(), 16u);
    EXPECT_FLOAT_EQ(reveal.shown(), 64.0f);
    EXPECT_EQ(reveal.cursor(), 63u);
    EXPECT_FLOAT_EQ(reveal.value(63), 1.0f);

    float       shown  = reveal.shown();
    std::size_t cursor = 63;
    while (reveal.active())
    {
        EXPECT_LE(reveal.shown(), shown);
        shown = reveal.shown();
        if (const auto at = reveal.cursor())
        {
            EXPECT_LE(*at, cursor);
            cursor = *at;
        }
        for (std::size_t slot = 0; static_cast<float>(slot) < reveal.shown(); ++slot)
            EXPECT_LE(reveal.value(slot), reveal.top() + 0.001f) << slot;
        reveal.update(0.016f);
    }
    EXPECT_LT(cursor, 4u);
    EXPECT_FLOAT_EQ(reveal.shown(), 16.0f);
    for (std::size_t slot = 0; slot < 16; ++slot)
        EXPECT_FLOAT_EQ(reveal.value(slot), static_cast<float>(slot + 1));
}

TEST(ArrayRevealTest, AnInterruptedPassContinuesFromWhatIsOnScreen)
{
    ArrayReveal reveal;
    reveal.start(descending(64), ascending(16));
    reveal.update(revealSeconds(64) * 0.3f);
    const std::vector<float> onScreen = reveal.visible();
    ASSERT_GT(onScreen.size(), 16u);
    ASSERT_LT(onScreen.size(), 64u);

    reveal.start(reveal.visible(), ascending(128));
    EXPECT_FLOAT_EQ(reveal.shown(), static_cast<float>(onScreen.size()));
    for (std::size_t slot = 0; slot < onScreen.size(); ++slot)
        EXPECT_FLOAT_EQ(reveal.value(slot), onScreen[slot]) << slot;
}
