// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Animation/StateFade.hpp"

#include <gtest/gtest.h>

#include <numeric>

using namespace Sortly;

namespace {

constexpr float kSlowStep = 1.0f;    // Seconds: far longer than any fade.
constexpr float kFastStep = 0.0001f; // Speed 100.

float weight(const StateFade& fade, ElementState state)
{
    return fade.weights(0)[std::to_underlying(state)];
}

float total(const StateFade& fade)
{
    const StateWeights& weights = fade.weights(0);
    return std::accumulate(weights.begin(), weights.end(), 0.0f);
}

StateFade oneElement()
{
    StateFade fade;
    fade.reset(1);
    return fade;
}

} // namespace

TEST(StateFadeTest, StartsIdle)
{
    const StateFade fade = oneElement();

    EXPECT_FLOAT_EQ(weight(fade, ElementState::Idle), 1.0f);
    EXPECT_FLOAT_EQ(total(fade), 1.0f);
}

TEST(StateFadeTest, AHighlightArrivesWithinTheFadeInTime)
{
    StateFade fade = oneElement();

    fade.update(0, ElementState::Compare, StateFade::kFadeInSeconds * 0.5f, kSlowStep, true);
    EXPECT_GT(weight(fade, ElementState::Compare), 0.5f);
    EXPECT_LT(weight(fade, ElementState::Compare), 0.95f);
    EXPECT_NEAR(total(fade), 1.0f, 1e-5f);

    fade.update(0, ElementState::Compare, StateFade::kFadeInSeconds * 0.5f, kSlowStep, true);
    EXPECT_GE(weight(fade, ElementState::Compare), 0.95f);
}

TEST(StateFadeTest, AHighlightLeavesMoreSlowlyThanItArrives)
{
    StateFade fade = oneElement();
    fade.update(0, ElementState::Write, 0.016f, kSlowStep, false);

    fade.update(0, ElementState::Idle, StateFade::kFadeOutSeconds * 0.5f, kSlowStep, true);
    EXPECT_GT(weight(fade, ElementState::Write), 0.05f);

    fade.update(0, ElementState::Idle, StateFade::kFadeOutSeconds * 0.5f, kSlowStep, true);
    EXPECT_LE(weight(fade, ElementState::Write), 0.05f);
    EXPECT_NEAR(total(fade), 1.0f, 1e-5f);
}

TEST(StateFadeTest, AtTopSpeedOneFrameShowsTheWholeHighlight)
{
    StateFade fade = oneElement();

    fade.update(0, ElementState::Compare, 0.016f, kFastStep, true);

    EXPECT_GT(weight(fade, ElementState::Compare), 0.999f);
}

TEST(StateFadeTest, WithoutSmoothingTheColorChangesAtOnce)
{
    StateFade fade = oneElement();

    fade.update(0, ElementState::Pivot, 0.0f, kSlowStep, false);

    EXPECT_FLOAT_EQ(weight(fade, ElementState::Pivot), 1.0f);
    EXPECT_FLOAT_EQ(weight(fade, ElementState::Idle), 0.0f);
}

TEST(StateFadeTest, AtTopSpeedTheTrailIsShortSoItDoesNotHideTheWork)
{
    StateFade fade = oneElement();
    fade.update(0, ElementState::Write, 0.016f, kFastStep, false);

    fade.update(0, ElementState::Idle, StateFade::kMinFadeOutSeconds, kFastStep, true);

    EXPECT_LE(weight(fade, ElementState::Write), 0.05f);
}

TEST(StateFadeTest, TheSortedColorStaysSoftAtAnySpeed)
{
    StateFade fade = oneElement();

    fade.update(0, ElementState::Sorted, StateFade::kMinFadeOutSeconds, kFastStep, true);

    EXPECT_LT(weight(fade, ElementState::Sorted), 0.95f);
}
