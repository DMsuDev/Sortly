// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/RunController.hpp"

#include <vigil/logging/log_system.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <vector>

using namespace Sortly;

namespace {

class RunControllerTest : public ::testing::Test
{
protected:
    // Sessions log, and Vigil asserts in Debug when it is not initialized.
    static void SetUpTestSuite() { vigil::LogSystem::Init({ .Main = { .Name = "SortlyTests" } }); }
    static void TearDownTestSuite() { vigil::LogSystem::Shutdown(); }

    // Two algorithms of very different lengths.
    void build()
    {
        m_Settings.algorithms = { { SortAlgorithmType::BubbleSort, 2 }, { SortAlgorithmType::QuickSort, 0 } };
        m_Run.requestStart(m_Settings);
        do
            m_Run.update(0.0f);
        while (m_Run.computing());
    }

    [[nodiscard]] const SortPlayback& playback(std::size_t slot) const { return m_Run.runs()[slot].playback; }

    [[nodiscard]] std::vector<SortValue> data(std::size_t slot) const
    {
        const auto values = playback(slot).getData();
        return { values.begin(), values.end() };
    }

    SessionManager m_Sessions;
    RunSettings    m_Settings;
    RunController  m_Run{ [this](SortAlgorithmType type, const RunSettings& settings) {
        return m_Sessions.createSession(type, datasetConfig(settings.elementCount));
    } };
};

} // namespace

TEST_F(RunControllerTest, EachRunCarriesItsColor)
{
    build();

    EXPECT_EQ(m_Run.runs()[0].color, 2);
    EXPECT_EQ(m_Run.runs()[1].color, 0);
}

TEST_F(RunControllerTest, TheTimelineIsAsLongAsTheLongestRun)
{
    EXPECT_EQ(m_Run.stepCount(), 0u);
    m_Run.seekAll(10); // Nothing to move yet.

    build();

    EXPECT_EQ(m_Run.stepCount(), std::max(playback(0).getTotalOperations(), playback(1).getTotalOperations()));
    EXPECT_EQ(m_Run.stepIndex(), 0u);
}

TEST_F(RunControllerTest, SeekingGivesTheSameDataAsSteppingThere)
{
    build();
    constexpr std::size_t kStep = 300;
    for (std::size_t i = 0; i < kStep; ++i)
        m_Run.stepAll(true);
    const auto bubble = data(0);
    const auto quick  = data(1);

    m_Run.stopAll();
    m_Run.seekAll(kStep); // Forward.
    EXPECT_EQ(m_Run.stepIndex(), kStep);
    EXPECT_EQ(data(0), bubble);
    EXPECT_EQ(data(1), quick);

    m_Run.seekAll(m_Run.stepCount());
    m_Run.seekAll(kStep); // Backward.
    EXPECT_EQ(data(0), bubble);
    EXPECT_EQ(data(1), quick);
}

TEST_F(RunControllerTest, AShorterRunWaitsAtItsEnd)
{
    build();
    const std::size_t bubble = playback(0).getTotalOperations();
    const std::size_t quick  = playback(1).getTotalOperations();
    ASSERT_LT(quick + 10, bubble);

    m_Run.seekAll(quick + 10);

    EXPECT_TRUE(playback(1).isFinished());
    EXPECT_EQ(playback(1).getCurrentOperationIndex(), quick);
    EXPECT_EQ(playback(0).getCurrentOperationIndex(), quick + 10);
    EXPECT_EQ(m_Run.stepIndex(), quick + 10);
}

TEST_F(RunControllerTest, SeekingPausesAndReachesBothEnds)
{
    build();
    m_Run.playAll();

    m_Run.seekAll(100);
    EXPECT_FALSE(m_Run.anyPlaying());

    m_Run.seekAll(m_Run.stepCount() + 1000);
    EXPECT_TRUE(m_Run.allFinished());
    EXPECT_EQ(m_Run.stepIndex(), m_Run.stepCount());

    m_Run.seekAll(0);
    EXPECT_TRUE(playback(0).isStopped());
    EXPECT_TRUE(playback(1).isStopped());
}
