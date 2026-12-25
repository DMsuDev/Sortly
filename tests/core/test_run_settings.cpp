// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/RunSettings.hpp"

#include <sortrace/algorithms/registry.hpp>

#include <gtest/gtest.h>

#include <vector>

using namespace Sortly;

namespace {

// The first algorithm is chosen already; this adds the next ones in registry order.
RunSettings fourChosen()
{
    RunSettings settings;
    for (const auto& info : sortrace::algorithms())
        if (!settings.full() && !settings.isSelected(info.type))
            settings.toggle(info.type);
    return settings;
}

std::vector<int> colors(const RunSettings& settings)
{
    std::vector<int> result;
    for (const SelectedAlgorithm& selected : settings.algorithms)
        result.push_back(selected.color);
    return result;
}

} // namespace

TEST(RunSettingsTest, StartsWithOneAlgorithm)
{
    const RunSettings settings;
    EXPECT_EQ(settings.algorithms.size(), RunSettings::kDefaultAlgorithms);
    EXPECT_TRUE(settings.complete());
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

TEST(RunSettingsTest, TheLastAlgorithmCannotBeRemoved)
{
    RunSettings settings;

    EXPECT_FALSE(settings.toggle(settings.algorithms.front().type));
    EXPECT_EQ(settings.algorithms.size(), 1u);
}

TEST(RunSettingsTest, AFifthAlgorithmIsRejected)
{
    RunSettings settings = fourChosen();
    ASSERT_TRUE(settings.full());

    for (const auto& info : sortrace::algorithms())
        if (!settings.isSelected(info.type))
        {
            EXPECT_FALSE(settings.toggle(info.type));
        }
    EXPECT_EQ(settings.algorithms.size(), RunSettings::kMaxSlots);
}

TEST(RunSettingsTest, RemovingOneKeepsTheColorsOfTheRest)
{
    RunSettings settings = fourChosen();
    ASSERT_EQ(colors(settings), (std::vector<int>{ 0, 1, 2, 3 }));

    EXPECT_TRUE(settings.toggle(settings.algorithms[1].type));
    EXPECT_EQ(colors(settings), (std::vector<int>{ 0, 2, 3 }));
}

TEST(RunSettingsTest, ANewAlgorithmTakesTheFirstFreeColor)
{
    RunSettings settings = fourChosen();
    const auto removed = settings.algorithms[1].type;
    settings.toggle(removed);

    EXPECT_TRUE(settings.toggle(removed));
    EXPECT_EQ(colors(settings), (std::vector<int>{ 0, 2, 3, 1 }));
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

    b.chart.gap = !a.chart.gap;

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

TEST(RunSettingsTest, TheGlowStartsAtMediumAndDoesNotRebuild)
{
    const RunSettings a;
    RunSettings       b = a;
    EXPECT_EQ(a.glow, GlowLevel::Medium);

    b.glow = GlowLevel::Intense;
    EXPECT_TRUE(a.sameRunAs(b));

    static_assert(glowFactor(GlowLevel::Subtle) == 0.45f);
    static_assert(glowFactor(GlowLevel::Medium) == 1.0f);
    static_assert(glowFactor(GlowLevel::Intense) == 1.9f);
}
