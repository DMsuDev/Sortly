// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Gui/Animation/BarMotion.hpp"

#include <gtest/gtest.h>
#include <memory>
#include <vector>

using namespace Sortly;

TEST(BarMotionTest, TracksSwapsAndResetsCleanlyOnStop)
{
    auto recording = std::make_shared<SortRecording>();
    recording->initial = { 30, 10, 20 };
    recording->operations = {
        SortOperation{ .type = SortOperationType::Swap, .indexA = 0, .indexB = 1 }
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
