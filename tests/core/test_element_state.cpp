// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Animation/ElementState.hpp"

#include <gtest/gtest.h>

#include <memory>

using namespace Sortly;

namespace {

// Each step leaves the next operation highlighted: after n steps the one at index n is on screen.
class ElementStateTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        auto recording = std::make_shared<SortRecording>();
        recording->initial = { 40, 30, 20, 10 };
        recording->operations = {
            SortOperation{ .type = SortOperationType::Compare, .indexA = 0, .indexB = 1 },
            SortOperation{ .type = SortOperationType::Compare, .indexA = 1, .indexB = 2 },
            SortOperation{ .type = SortOperationType::Swap, .indexA = 0, .indexB = 1 },
            SortOperation{ .type = SortOperationType::Overwrite, .indexA = 3, .valueA = 15, .valueB = 10 },
            SortOperation{ .type = SortOperationType::MarkSet, .indexA = 2, .mark = sortrace::MarkRole::Pivot },
            SortOperation{ .type = SortOperationType::Compare, .indexA = 2, .indexB = 3 },
        };
        ASSERT_TRUE(m_Playback.load(recording));
        snap();
    }

    void step(int count = 1)
    {
        for (int i = 0; i < count; ++i)
            m_Playback.stepForward();
        snap();
    }

    void snap() { m_Motion.update(m_Playback, 0.016f, 0.0f, false); }

    [[nodiscard]] ElementState state(std::size_t slot, std::size_t swept = 0) const
    {
        return elementState(m_Playback, &m_Motion, slot, swept);
    }

    SortPlayback m_Playback;
    BarMotion    m_Motion;
};

} // namespace

TEST_F(ElementStateTest, EverythingIsIdleWhileStopped)
{
    for (std::size_t slot = 0; slot < 4; ++slot)
        EXPECT_EQ(state(slot), ElementState::Idle) << slot;
}

TEST_F(ElementStateTest, TheSlotsOfTheCurrentComparisonAreCompare)
{
    step(); // Comparing 1 and 2.

    EXPECT_EQ(state(1), ElementState::Compare);
    EXPECT_EQ(state(2), ElementState::Compare);
}

TEST_F(ElementStateTest, SwapsAndOverwritesAreWrites)
{
    step(2); // Swapping 0 and 1.
    EXPECT_EQ(state(0), ElementState::Write);
    EXPECT_EQ(state(1), ElementState::Write);

    step(); // Overwriting 3.
    EXPECT_EQ(state(3), ElementState::Write);
}

TEST_F(ElementStateTest, ThePivotWinsOverTheCurrentOperation)
{
    step(5); // Pivot set on 2, comparing 2 and 3.

    EXPECT_EQ(state(2), ElementState::Pivot);
    EXPECT_EQ(state(3), ElementState::Compare);
}

TEST_F(ElementStateTest, AnElementIsPlacedOnceItsSlotIsSettledAndItsBarHasArrived)
{
    step(3); // The swap of 0 and 1 is applied; nothing touches them again.
    EXPECT_EQ(state(0), ElementState::Placed);
    EXPECT_EQ(state(3), ElementState::Write); // Still to be overwritten.

    BarMotion behind; // Its bars are where they were before the swap.
    SortPlayback stopped;
    ASSERT_TRUE(stopped.load(m_Playback.getRecording()));
    behind.update(stopped, 0.016f, 0.0f, false);
    behind.update(m_Playback, 0.0f, 1.0f, true); // No time has passed: the bars have not moved yet.

    EXPECT_EQ(elementState(m_Playback, &behind, 0, 0), ElementState::Idle);
}

TEST_F(ElementStateTest, AFinishedPlaybackIsSortedAsFarAsTheSweepHasCome)
{
    step(6);
    ASSERT_TRUE(m_Playback.isFinished());

    EXPECT_EQ(state(0, 2), ElementState::Sorted);
    EXPECT_EQ(state(1, 2), ElementState::Sorted);
    EXPECT_EQ(state(2, 2), ElementState::Placed);
}
