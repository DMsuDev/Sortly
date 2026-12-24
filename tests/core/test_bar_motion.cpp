// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Animation/BarMotion.hpp"

#include <gtest/gtest.h>
#include <memory>
#include <vector>

using namespace Sortly;

TEST(BarMotionTest, TracksSwapsAndResetsCleanlyOnStop)
{
    auto recording = std::make_shared<SortRecording>();
    recording->initial = { 30, 10, 20 };
    recording->operations = {
        SortOperation{ .type = SortOperationType::Swap, .indexA = 0, .indexB = 1 },
    };

    SortPlayback playback;
    ASSERT_TRUE(playback.load(recording));

    BarMotion motion;
    motion.update(playback, 0.016f, 0.0f, false);
    ASSERT_EQ(motion.size(), 3u);
    EXPECT_EQ(motion.owner(0), 0u);
    EXPECT_EQ(motion.owner(1), 1u);

    playback.stepForward();
    motion.update(playback, 0.016f, 0.0f, false); // Snap immediately (smooth = false)
    EXPECT_EQ(motion.owner(0), 1u);
    EXPECT_EQ(motion.owner(1), 0u);
    EXPECT_FLOAT_EQ(motion.x(1), 0.0f);
    EXPECT_FLOAT_EQ(motion.x(0), 1.0f);

    playback.stop();
    motion.update(playback, 0.016f, 0.0f, false);
    EXPECT_EQ(motion.owner(0), 0u);
    EXPECT_EQ(motion.owner(1), 1u);
}

TEST(BarMotionTest, LevelsEaseInPlaceAfterSwapsAndOverwrites)
{
    auto recording = std::make_shared<SortRecording>();
    recording->initial = { 30, 10, 20 };
    recording->operations = {
        SortOperation{ .type = SortOperationType::Swap, .indexA = 0, .indexB = 1 },
        SortOperation{ .type = SortOperationType::Overwrite, .indexA = 2, .valueA = 50 },
    };

    SortPlayback playback;
    ASSERT_TRUE(playback.load(recording));

    BarMotion motion;
    motion.update(playback, 0.016f, 0.1f, true);
    EXPECT_FLOAT_EQ(motion.level(0), 30.0f);

    playback.stepForward();
    motion.update(playback, 0.05f, 0.1f, true); // Halfway: one slot goes down and the other up.
    EXPECT_GT(motion.level(0), 10.0f);
    EXPECT_LT(motion.level(0), 30.0f);
    EXPECT_GT(motion.level(1), 10.0f);
    EXPECT_LT(motion.level(1), 30.0f);

    playback.stepForward();
    motion.update(playback, 10.0f, 0.1f, true);
    for (std::size_t slot = 0; slot < motion.size(); ++slot)
        EXPECT_NEAR(motion.level(slot), static_cast<float>(playback.getData()[slot]), 0.01f);
}
