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
