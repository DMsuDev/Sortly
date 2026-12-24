// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Animation/RunVisuals.hpp"
#include "Sortly/SessionManager.hpp"

#include <vigil/logging/log_system.h>

#include <gtest/gtest.h>
#include <memory>
#include <vector>

using namespace Sortly;

namespace {

class RunVisualsTest : public ::testing::Test
{
protected:
    // Sessions log, and Vigil asserts in Debug when it is not initialized.
    static void SetUpTestSuite() { vigil::LogSystem::Init({ .Main = { .Name = "SortlyTests" } }); }
    static void TearDownTestSuite() { vigil::LogSystem::Shutdown(); }
};

} // namespace

TEST_F(RunVisualsTest, BarsReachTheirSlotWithinOneStepDelay)
{
    auto recording = std::make_shared<SortRecording>();
    recording->initial = { 30, 10, 20 };
    recording->operations = {
        SortOperation{ .type = SortOperationType::Swap, .indexA = 0, .indexB = 1 },
    };

    SessionManager sessions;
    std::vector<Sortly::Run> runs(1);
    runs[0].session = sessions.createSession(SortAlgorithmType::BubbleSort, DataSetConfig{}).session;
    ASSERT_TRUE(runs[0].session);
    ASSERT_TRUE(runs[0].playback.load(recording));

    constexpr float kDelayMs = 100.0f;

    RunVisuals visuals;
    visuals.update(runs, 0.0f, kDelayMs, true);
    runs[0].playback.stepForward();
    for (int frame = 0; frame < 10; ++frame)
        visuals.update(runs, kDelayMs * 0.001f / 10.0f, kDelayMs, true);

    const RunVisual* visual = visuals.visualFor(runs[0]);
    ASSERT_NE(visual, nullptr);

    // 0.05 slots is how close ArrayPlot wants a bar before painting it as placed.
    EXPECT_NEAR(visual->motion.x(visual->motion.owner(0)), 0.0f, 0.05f);
    EXPECT_NEAR(visual->motion.x(visual->motion.owner(1)), 1.0f, 0.05f);
}

namespace {

constexpr float kStepMs = 100.0f;

// A run over { 30, 10, 20 } that compares, swaps and compares again.
void loadSwapRun(SessionManager& sessions, std::vector<Sortly::Run>& runs)
{
    auto recording = std::make_shared<SortRecording>();
    recording->initial = { 30, 10, 20 };
    recording->operations = {
        SortOperation{ .type = SortOperationType::Compare, .indexA = 0, .indexB = 1 },
        SortOperation{ .type = SortOperationType::Swap, .indexA = 0, .indexB = 1 },
        SortOperation{ .type = SortOperationType::Compare, .indexA = 1, .indexB = 2 },
    };

    runs[0].session = sessions.createSession(SortAlgorithmType::BubbleSort, DataSetConfig{}).session;
    ASSERT_TRUE(runs[0].session);
    ASSERT_TRUE(runs[0].playback.load(recording));
}

void settle(RunVisuals& visuals, std::span<const Sortly::Run> runs)
{
    for (int frame = 0; frame < 120; ++frame)
        visuals.update(runs, 0.016f, kStepMs, true);
}

StateWeights weightsAt(const RunVisuals& visuals, const Sortly::Run& run, std::size_t slot)
{
    const RunVisual* visual = visuals.visualFor(run);
    return visual->fade.weights(visual->motion.owner(slot));
}

float at(const StateWeights& weights, ElementState state) { return weights[std::to_underlying(state)]; }

} // namespace

TEST_F(RunVisualsTest, AHighlightTravelsWithItsBarThroughASwap)
{
    SessionManager sessions;
    std::vector<Sortly::Run> runs(1);
    loadSwapRun(sessions, runs);

    RunVisuals visuals;
    visuals.update(runs, 0.0f, kStepMs, true);
    runs[0].playback.stepForward(); // Swap(0, 1) is next: both are about to be written.
    settle(visuals, runs);
    ASSERT_GT(at(weightsAt(visuals, runs[0], 0), ElementState::Write), 0.99f);

    runs[0].playback.stepForward();
    visuals.update(runs, 0.0f, kStepMs, true); // No time has passed, so only the swap has happened.

    // The bar now in slot 1 was in slot 0, and it keeps its color while it fades.
    EXPECT_GT(at(weightsAt(visuals, runs[0], 1), ElementState::Write), 0.99f);
}

TEST_F(RunVisualsTest, SteppingBackRestoresThePreviousColors)
{
    SessionManager sessions;
    std::vector<Sortly::Run> runs(1);
    loadSwapRun(sessions, runs);

    RunVisuals visuals;
    visuals.update(runs, 0.0f, kStepMs, true);
    runs[0].playback.stepForward();
    settle(visuals, runs);
    const std::vector<StateWeights> before = { weightsAt(visuals, runs[0], 0), weightsAt(visuals, runs[0], 1),
                                               weightsAt(visuals, runs[0], 2), };
    ASSERT_GT(at(before[0], ElementState::Write), 0.99f);

    runs[0].playback.stepForward();
    settle(visuals, runs);
    runs[0].playback.stepBackward();
    settle(visuals, runs);

    for (std::size_t slot = 0; slot < 3; ++slot)
    {
        const StateWeights now = weightsAt(visuals, runs[0], slot);
        for (std::size_t state = 0; state < now.size(); ++state)
            EXPECT_NEAR(now[state], before[slot][state], 0.01f) << "slot " << slot << " state " << state;
    }
}

TEST_F(RunVisualsTest, StopClearsTheColorsAtOnce)
{
    SessionManager sessions;
    std::vector<Sortly::Run> runs(1);
    loadSwapRun(sessions, runs);

    RunVisuals visuals;
    visuals.update(runs, 0.0f, kStepMs, true);
    runs[0].playback.stepForward();
    runs[0].playback.stepForward();
    settle(visuals, runs);
    ASSERT_LT(at(weightsAt(visuals, runs[0], 1), ElementState::Idle), 0.01f);

    runs[0].playback.stop();
    visuals.update(runs, 0.0f, kStepMs, true);

    for (std::size_t slot = 0; slot < 3; ++slot)
        EXPECT_FLOAT_EQ(at(weightsAt(visuals, runs[0], slot), ElementState::Idle), 1.0f) << slot;
}

TEST(RunVisualTest, TheSweepGlowStartsAtFullStrengthAndFadesOnceItHasPassed)
{
    const float halfway = RunVisual::kSweepSeconds * 0.5f + 0.001f;
    EXPECT_FLOAT_EQ(RunVisual::sweepGlow(halfway, 6, 10), 0.0f);      // Not reached yet.
    EXPECT_NEAR(RunVisual::sweepGlow(halfway, 5, 10), 1.0f, 0.01f);   // Just reached.
    EXPECT_GT(RunVisual::sweepGlow(halfway, 3, 10), 0.0f);
    EXPECT_LT(RunVisual::sweepGlow(halfway, 3, 10), 1.0f);
    EXPECT_FLOAT_EQ(RunVisual::sweepGlow(10.0f, 9, 10), 0.0f);
}

namespace {

std::vector<Sortly::Run> oneRun(SessionManager& sessions, std::uint32_t seed)
{
    sessions.setSeed(seed);
    std::vector<Sortly::Run> runs(1);
    runs[0].session = sessions.createSession(SortAlgorithmType::BubbleSort, DataSetConfig{ .count = 32 }).session;
    return runs;
}

} // namespace

TEST_F(RunVisualsTest, ACardAppearsAndThenPassesFromWhatItShowedToTheNewData)
{
    SessionManager sessions;
    auto runs = oneRun(sessions, 1);

    RunVisuals visuals;
    visuals.update(runs, 0.0f, kStepMs, true); // Still computing: the pass does not wait for the timeline.
    const RunVisual* visual = visuals.visualFor(runs[0]);
    ASSERT_NE(visual, nullptr);
    ASSERT_TRUE(visual->reveal.active());
    EXPECT_FLOAT_EQ(visual->reveal.shown(), 1.0f);

    visuals.update(runs, 10.0f, kStepMs, true);
    const std::vector<SortValue> before(runs[0].currentData().begin(), runs[0].currentData().end());

    runs = oneRun(sessions, 2);
    visuals.update(runs, 0.0f, kStepMs, true);
    visual = visuals.visualFor(runs[0]);
    ASSERT_TRUE(visual->reveal.active());
    EXPECT_FLOAT_EQ(visual->reveal.shown(), 32.0f);
    for (std::size_t slot = 0; slot < before.size(); ++slot)
        EXPECT_FLOAT_EQ(visual->reveal.value(slot), static_cast<float>(before[slot])) << slot;
}

TEST_F(RunVisualsTest, TheSameDataInANewSessionDoesNotAnimate)
{
    SessionManager sessions;
    auto runs = oneRun(sessions, 1);

    RunVisuals visuals;
    visuals.update(runs, 10.0f, kStepMs, true);
    runs = oneRun(sessions, 1); // Another algorithm over the same data.
    visuals.update(runs, 0.0f, kStepMs, true);

    EXPECT_FALSE(visuals.visualFor(runs[0])->reveal.active());
}

TEST_F(RunVisualsTest, PlayingOrTurningAnimationsOffEndsThePass)
{
    SessionManager sessions;
    std::vector<Sortly::Run> runs(1);
    loadSwapRun(sessions, runs);

    RunVisuals still;
    still.update(runs, 0.0f, kStepMs, false);
    EXPECT_FALSE(still.visualFor(runs[0])->reveal.active());

    RunVisuals visuals;
    visuals.update(runs, 0.0f, kStepMs, true);
    ASSERT_TRUE(visuals.visualFor(runs[0])->reveal.active());

    runs[0].playback.stepForward();
    visuals.update(runs, 0.0f, kStepMs, true);
    EXPECT_FALSE(visuals.visualFor(runs[0])->reveal.active());
}
