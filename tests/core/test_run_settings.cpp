// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/RunSettings.hpp"

#include <gtest/gtest.h>

using namespace Sortly;

TEST(RunSettingsTest, DefaultStateIsCompleteAndWithinBounds)
{
    RunSettings settings;
    EXPECT_TRUE(settings.complete());
    EXPECT_EQ(settings.algorithms.size(), settings.capacity());
    EXPECT_GE(settings.elementCount, RunSettings::kMinElements);
    EXPECT_LE(settings.elementCount, RunSettings::kMaxElements);
}

TEST(RunSettingsTest, SpeedRunsFromEightToTenThousandStepsPerSecond)
{
    RunSettings settings;

    settings.speed = RunSettings::kMinSpeed;
    EXPECT_FLOAT_EQ(settings.stepDelayMs(), 125.0f);

    float previous = settings.stepDelayMs();
    while (settings.speed < RunSettings::kMaxSpeed)
    {
        ++settings.speed;
        EXPECT_LT(settings.stepDelayMs(), previous);
        previous = settings.stepDelayMs();
    }
    EXPECT_NEAR(1000.0f / settings.stepDelayMs(), 10'000.0f, 300.0f);
}

TEST(RunSettingsTest, SingleViewReplacesSelectedAlgorithm)
{
    RunSettings settings;
    settings.setView(ViewMode::Single);
    ASSERT_EQ(settings.algorithms.size(), 1u);

    const auto initial = settings.algorithms.front();
    EXPECT_FALSE(settings.toggle(initial)); // Clicking the active one in Single view is a no-op.

    const auto other = (initial == SortAlgorithmType::BubbleSort)
        ? SortAlgorithmType::QuickSort
        : SortAlgorithmType::BubbleSort;

    EXPECT_TRUE(settings.toggle(other));
    EXPECT_EQ(settings.algorithms.front(), other);
}

TEST(RunSettingsTest, SameRunAsIgnoresPlaybackSpeedAndMotion)
{
    RunSettings a;
    RunSettings b = a;

    b.speed        = RunSettings::kMaxSpeed;
    b.smoothMotion = !a.smoothMotion;
    EXPECT_TRUE(a.sameRunAs(b));

    b.elementCount += 1;
    EXPECT_FALSE(a.sameRunAs(b));
}

TEST(RunSettingsTest, SameRunAsIgnoresTheChartSettings)
{
    RunSettings a;
    RunSettings b = a;

    b.chart.barGap = !a.chart.barGap;

    EXPECT_TRUE(a.sameRunAs(b));
}

TEST(RunSettingsTest, LargerArraysPlayTheirStepsFaster)
{
    RunSettings settings;
    const float usual = settings.stepDelayMs();

    settings.elementCount = RunSettings::kMinElements;
    EXPECT_FLOAT_EQ(settings.stepDelayMs(), usual);

    settings.elementCount = RunSettings::kMaxElements;
    EXPECT_FLOAT_EQ(settings.stepDelayMs(), usual / 16.0f);
}
