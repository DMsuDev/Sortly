// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/ConsoleLog.hpp"

#include <gtest/gtest.h>

#include <deque>
#include <string>

using namespace Sortly;

namespace {

class ConsoleLogTest : public ::testing::Test
{
protected:
    void SetUp() override { ConsoleLog::instance().clear(); }
    void TearDown() override { ConsoleLog::instance().clear(); }

    static std::deque<ConsoleLine> lines()
    {
        std::deque<ConsoleLine> copy;
        ConsoleLog::instance().visit([&](const std::deque<ConsoleLine>& all) { copy = all; });
        return copy;
    }
};

} // namespace

TEST_F(ConsoleLogTest, ALineStartsWithTheTimeAndItsLevel)
{
    ConsoleLog::instance().push(vigil::LogLevel::Warn, "low disk");

    ASSERT_EQ(lines().size(), 1u);
    const std::string text = lines().front().text;
    EXPECT_EQ(lines().front().level, vigil::LogLevel::Warn);
    ASSERT_GE(text.size(), 8u);
    EXPECT_EQ(text[2], ':');
    EXPECT_EQ(text[5], ':');
    EXPECT_EQ(text.substr(8), "  Warn  low disk");
}

TEST_F(ConsoleLogTest, KeepsOnlyTheNewestLines)
{
    for (std::size_t i = 0; i < ConsoleLog::kCapacity + 5; ++i)
        ConsoleLog::instance().push(vigil::LogLevel::Info, "line " + std::to_string(i));

    ASSERT_EQ(lines().size(), ConsoleLog::kCapacity);
    EXPECT_TRUE(lines().front().text.ends_with("line 5"));
}
