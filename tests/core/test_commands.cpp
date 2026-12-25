// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Commands.hpp"
#include "Sortly/RunController.hpp"

#include <vigil/logging/log_system.h>

#include <gtest/gtest.h>

using namespace Sortly;

namespace {

class CommandsTest : public ::testing::Test
{
protected:
    // Sessions log, and Vigil asserts in Debug when it is not initialized.
    static void SetUpTestSuite() { vigil::LogSystem::Init({ .Main = { .Name = "SortlyTests" } }); }
    static void TearDownTestSuite() { vigil::LogSystem::Shutdown(); }

    bool send(AppCommand command) { return applyRunCommand(command, m_Settings, m_Run); }

    // A frame with no elapsed time: queued runs are built, playback does not advance.
    void build()
    {
        do
            m_Run.update(0.0f);
        while (m_Run.computing());
    }

    [[nodiscard]] std::size_t step() const { return m_Run.runs().front().playback.getCurrentOperationIndex(); }

    SessionManager m_Sessions;
    RunSettings    m_Settings;
    RunController  m_Run{ [this](SortAlgorithmType type, const RunSettings& settings) {
        return m_Sessions.createSession(type, DataSetConfig{ .count = settings.elementCount });
    } };
};

} // namespace

TEST_F(CommandsTest, PlaybackWaitsForRunsThatMatchTheSettings)
{
    send(AppCommand::StepForward); // Nothing built yet.
    send(AppCommand::ResetAll);
    build();

    send(AppCommand::StepForward);
    EXPECT_EQ(step(), 1u);

    m_Settings.elementCount += 1; // The runs on screen are now stale.
    send(AppCommand::StepForward);
    send(AppCommand::TogglePlay);
    EXPECT_EQ(step(), 1u);
    EXPECT_FALSE(m_Run.anyPlaying());
}

TEST_F(CommandsTest, TogglePlayStartsAndThenPauses)
{
    send(AppCommand::ResetAll);
    build();

    send(AppCommand::TogglePlay);
    EXPECT_TRUE(m_Run.anyPlaying());
    send(AppCommand::TogglePlay);
    EXPECT_FALSE(m_Run.anyPlaying());
}

TEST_F(CommandsTest, NewArrayPicksAnotherSeedAndRebuilds)
{
    const auto seed = m_Settings.seed;
    send(AppCommand::NewArray);
    build();

    EXPECT_NE(m_Settings.seed, seed);
    EXPECT_TRUE(m_Run.canDrive(m_Settings));
}

TEST_F(CommandsTest, WindowCommandsAreLeftToTheApplication)
{
    EXPECT_FALSE(send(AppCommand::Exit));
    EXPECT_FALSE(send(AppCommand::ApplyTheme));
    EXPECT_TRUE(send(AppCommand::Pause));
}

TEST_F(CommandsTest, ShowingAnotherViewKeepsThePlaybackGoing)
{
    send(AppCommand::ResetAll);
    build();
    send(AppCommand::StepForward);

    EXPECT_TRUE(send(AppCommand::ShowLines));
    EXPECT_EQ(m_Settings.chart.view, ChartView::Lines);
    build();
    EXPECT_EQ(step(), 1u);

    EXPECT_TRUE(send(AppCommand::ShowHeatmap));
    EXPECT_EQ(m_Settings.chart.view, ChartView::Heatmap);

    EXPECT_TRUE(send(AppCommand::ShowBars));
    EXPECT_EQ(m_Settings.chart.view, ChartView::Bars);
}

TEST_F(CommandsTest, TheLargestArrayIsComputedAndLoaded)
{
    ASSERT_EQ(RunSettings::kMaxElements, 1024);
    m_Settings.elementCount = RunSettings::kMaxElements;
    m_Settings.algorithms   = { { SortAlgorithmType::BubbleSort } }; // The longest recording there is.

    send(AppCommand::ResetAll);
    build();

    ASSERT_EQ(m_Run.runs().size(), 1u);
    EXPECT_EQ(m_Run.runs().front().error, RunError::None);
    EXPECT_TRUE(m_Run.runs().front().ready());
    EXPECT_EQ(m_Run.runs().front().playback.getData().size(), 1024u);
}

TEST_F(CommandsTest, GoingBackToTheStartKeepsTheRuns)
{
    send(AppCommand::ResetAll);
    build();
    send(AppCommand::StepForward);
    const auto seed = m_Settings.seed;

    EXPECT_TRUE(send(AppCommand::Stop));
    build();

    EXPECT_EQ(step(), 0u);
    EXPECT_EQ(m_Settings.seed, seed);
    EXPECT_TRUE(m_Run.canDrive(m_Settings));
}
