// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Gui/RunSettings.hpp"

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

    b.speed        = 32.0f;
    b.smoothMotion = !a.smoothMotion;
    EXPECT_TRUE(a.sameRunAs(b));

    b.elementCount += 1;
    EXPECT_FALSE(a.sameRunAs(b));
}
