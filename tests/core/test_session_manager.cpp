// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/SessionManager.hpp"

#include <vigil/logging/log_system.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <set>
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

TEST_F(SessionManagerTest, EveryElementOfTheLargestArrayHasItsOwnValue)
{
    const auto session = m_Sessions.createSession(SortAlgorithmType::BubbleSort, datasetConfig(1024)).session;
    ASSERT_TRUE(session);

    const auto data = session->getData();
    const std::set<SortValue> distinct(data.begin(), data.end());

    EXPECT_EQ(data.size(), 1024u);
    EXPECT_EQ(distinct.size(), 1024u);
}

TEST_F(SessionManagerTest, SmallArraysKeepTheUsualRangeOfValues)
{
    const auto session = m_Sessions.createSession(SortAlgorithmType::BubbleSort, datasetConfig(64)).session;
    ASSERT_TRUE(session);

    const auto data = session->getData();

    EXPECT_EQ(data.size(), 64u);
    EXPECT_EQ(*std::ranges::max_element(data), 500);
}
