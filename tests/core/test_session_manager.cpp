// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/SessionManager.hpp"

#include <vigil/logging/log_system.h>

#include <gtest/gtest.h>
#include <vector>

using namespace Sortly;

namespace {

class SessionManagerTest : public ::testing::Test
{
protected:
    // Sessions log, and Vigil asserts in Debug when it is not initialized.
    static void SetUpTestSuite() { vigil::LogSystem::Init({ .Main = { .Name = "SortlyTests" } }); }
    static void TearDownTestSuite() { vigil::LogSystem::Shutdown(); }

    std::vector<SortValue> dataFor(SortAlgorithmType type)
    {
        const auto session = m_Sessions.createSession(type, DataSetConfig{ .count = 64 }).session;
        if (!session)
            return {};

        const auto data = session->getData();
        return { data.begin(), data.end() };
    }

    SessionManager m_Sessions;
};

} // namespace

TEST_F(SessionManagerTest, TheSameSeedGivesEveryAlgorithmTheSameData)
{
    m_Sessions.setSeed(7);

    const auto first = dataFor(SortAlgorithmType::BubbleSort);

    ASSERT_EQ(first.size(), 64u);
    EXPECT_EQ(first, dataFor(SortAlgorithmType::QuickSort));
}

TEST_F(SessionManagerTest, AnotherSeedGivesOtherData)
{
    m_Sessions.setSeed(7);
    const auto first = dataFor(SortAlgorithmType::BubbleSort);

    m_Sessions.setSeed(8);

    EXPECT_NE(first, dataFor(SortAlgorithmType::BubbleSort));
}
