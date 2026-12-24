// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Animation/ChartElements.hpp"

#include <gtest/gtest.h>

#include <memory>
#include <numeric>
#include <utility>
#include <vector>

using namespace Sortly;

namespace {

constexpr auto kIdle    = std::to_underlying(ElementState::Idle);
constexpr auto kCompare = std::to_underlying(ElementState::Compare);

// 64 values, 1 to 64, with a swap of the first two as the only operation.
class ChartElementsTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        auto recording = std::make_shared<SortRecording>();
        recording->initial.resize(64);
        std::iota(recording->initial.begin(), recording->initial.end(), 1);
        recording->operations = { SortOperation{ .type = SortOperationType::Swap, .indexA = 0, .indexB = 1 } };
        ASSERT_TRUE(m_Playback.load(recording));
        m_Motion.update(m_Playback, 0.0f, 0.0f, false);
        m_Fade.reset(m_Motion.size());
    }

    void collect(int step, bool slide)
    {
        collectElements(m_Playback.getData(), &m_Motion, &m_Fade, step, slide, m_Out);
    }

    SortPlayback              m_Playback;
    BarMotion                 m_Motion;
    StateFade                 m_Fade;
    std::vector<ChartElement> m_Out;
};

} // namespace

TEST(DownsampleTest, KeepsAtLeastSixteenElements)
{
    EXPECT_EQ(effectiveDownsample(1, 1024), 1);
    EXPECT_EQ(effectiveDownsample(16, 1024), 16);
    EXPECT_EQ(effectiveDownsample(16, 64), 4);
    EXPECT_EQ(effectiveDownsample(16, 63), 4); // 16 drawn: 0, 4, ... 60.
    EXPECT_EQ(effectiveDownsample(16, 16), 1);
    EXPECT_EQ(effectiveDownsample(2, 1024), 2);
    EXPECT_EQ(effectiveDownsample(0, 64), 1);
    EXPECT_EQ(effectiveDownsample(16, 0), 1);
}

TEST_F(ChartElementsTest, DrawsOneOfEveryNInItsPlace)
{
    collect(4, false);

    ASSERT_EQ(m_Out.size(), 16u);
    for (std::size_t i = 0; i < m_Out.size(); ++i)
    {
        EXPECT_EQ(m_Out[i].slot, i * 4);
        EXPECT_FLOAT_EQ(m_Out[i].x, static_cast<float>(i));
        EXPECT_FLOAT_EQ(m_Out[i].value, static_cast<float>(i * 4 + 1));
        EXPECT_FLOAT_EQ(m_Out[i].weights[kIdle], 1.0f);
    }
}

TEST_F(ChartElementsTest, AGroupLightsUpWhenAnyOfItsElementsIsInPlay)
{
    m_Fade.update(6, ElementState::Compare, 1.0f, 0.1f, false);
    collect(4, false);

    ASSERT_EQ(m_Out.size(), 16u);
    EXPECT_FLOAT_EQ(m_Out[1].weights[kCompare], 1.0f); // Slots 4 to 7, drawn as slot 4.
    EXPECT_FLOAT_EQ(m_Out[1].weights[kIdle], 0.0f);
    EXPECT_FLOAT_EQ(m_Out[0].weights[kCompare], 0.0f);
}

TEST_F(ChartElementsTest, APartialHighlightKeepsTheWeightsAddingUpToOne)
{
    m_Fade.update(6, ElementState::Compare, 0.01f, 0.1f, true);
    const float partial = m_Fade.weights(6)[kCompare];
    ASSERT_GT(partial, 0.0f);
    ASSERT_LT(partial, 1.0f);

    collect(4, false);

    ASSERT_EQ(m_Out.size(), 16u);
    EXPECT_FLOAT_EQ(m_Out[1].weights[kCompare], partial);
    float total = 0.0f;
    for (const float weight : m_Out[1].weights)
        total += weight;
    EXPECT_NEAR(total, 1.0f, 1e-5f);
}

TEST_F(ChartElementsTest, FollowsTheSlidingBarsOnlyWhenAskedTo)
{
    m_Playback.stepForward();
    m_Motion.update(m_Playback, 0.05f, 0.1f, true); // Halfway through the swap.

    collect(1, true);
    ASSERT_EQ(m_Out.size(), 64u);
    EXPECT_GT(m_Out[0].x, 0.0f);
    EXPECT_LT(m_Out[0].x, 1.0f);

    collect(1, false);
    ASSERT_EQ(m_Out.size(), 64u);
    EXPECT_FLOAT_EQ(m_Out[0].x, 0.0f);
    EXPECT_FLOAT_EQ(m_Out[0].value, m_Motion.level(0));
}

TEST_F(ChartElementsTest, WithoutAnimationShowsTheDataAtRest)
{
    collectElements(m_Playback.getData(), nullptr, nullptr, 2, false, m_Out);

    ASSERT_EQ(m_Out.size(), 32u);
    EXPECT_FLOAT_EQ(m_Out[3].value, 7.0f);
    EXPECT_FLOAT_EQ(m_Out[3].weights[kIdle], 1.0f);
}

TEST_F(ChartElementsTest, AGroupShowsTheElementTheAlgorithmTouchedLast)
{
    auto recording = std::make_shared<SortRecording>();
    recording->initial.resize(64);
    std::iota(recording->initial.begin(), recording->initial.end(), 1);
    recording->operations = {
        SortOperation{ .type = SortOperationType::Compare, .indexA = 6, .indexB = 41 },
        SortOperation{ .type = SortOperationType::Compare, .indexA = 13, .indexB = 50 },
        SortOperation{ .type = SortOperationType::Compare, .indexA = 5, .indexB = 41 },
    };
    ASSERT_TRUE(m_Playback.load(recording));

    // Two steps in one frame: neither of them may go unnoticed.
    m_Playback.stepForward();
    m_Playback.stepForward();
    m_Motion.update(m_Playback, 0.0f, 0.0f, false);
    collect(4, false);
    ASSERT_EQ(m_Out.size(), 16u);
    EXPECT_EQ(m_Out[1].slot, 6u);
    EXPECT_FLOAT_EQ(m_Out[1].value, 7.0f);
    EXPECT_EQ(m_Out[3].slot, 13u);
    EXPECT_EQ(m_Out[0].slot, 0u); // Untouched groups keep their first element.

    m_Playback.stepForward();
    m_Motion.update(m_Playback, 0.0f, 0.0f, false);
    collect(4, false);
    EXPECT_EQ(m_Out[1].slot, 5u);
    EXPECT_FLOAT_EQ(m_Out[1].value, 6.0f);

    m_Playback.stop();
    m_Motion.update(m_Playback, 0.0f, 0.0f, false);
    collect(4, false);
    EXPECT_EQ(m_Out[1].slot, 4u);
}

TEST(RevealElementsTest, DrawsWhatHasEnteredAndLightsTheGroupUnderTheCursor)
{
    ArrayReveal reveal;
    reveal.start({}, std::vector<float>(64, 10.0f));
    reveal.update(revealSeconds(64) * 0.25f);
    const std::size_t at = reveal.cursor().value_or(0);
    ASSERT_NE(at % 4, 0u); // Under the cursor, but not the element drawn for its group.
    const std::size_t group = at / 4;

    std::vector<ChartElement> out;
    collectElements(reveal, 4, out);

    ASSERT_EQ(out.size(), group + 1);
    EXPECT_EQ(out.back().slot, group * 4);
    EXPECT_FLOAT_EQ(out.back().x, static_cast<float>(group));
    EXPECT_FLOAT_EQ(out.back().weights[kIdle], 1.0f);
    EXPECT_GE(out.back().glow, reveal.glow(at));
    EXPECT_FLOAT_EQ(out.front().value, 10.0f);
    EXPECT_FLOAT_EQ(out.front().glow, 0.0f);
}
