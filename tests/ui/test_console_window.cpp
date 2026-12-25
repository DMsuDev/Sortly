// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/ConsoleLog.hpp"
#include "Sortly/UiState.hpp"

#include "../../libs/ui/src/Panels/Sections/Sections.hpp"

#include <imgui.h>
#include <imgui_internal.h>

#include <gtest/gtest.h>

#include <cstring>

using namespace Sortly;

namespace {

class ConsoleWindowTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ImGui::CreateContext();
        ImGuiIO& io    = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.DisplaySize = ImVec2(1280.0f, 720.0f);
        unsigned char* pixels = nullptr;
        int width  = 0;
        int height = 0;
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

        ConsoleLog::instance().clear();
        m_State.console.detached = true;
    }

    void TearDown() override
    {
        ConsoleLog::instance().clear();
        ImGui::DestroyContext();
    }

    static void pushLines(const std::size_t count)
    {
        for (std::size_t i = 0; i < count; ++i)
            ConsoleLog::instance().push(vigil::LogLevel::Info, "line");
    }

    void frames(const int count)
    {
        for (int i = 0; i < count; ++i)
        {
            ImGui::NewFrame();
            drawDetachedConsole(m_State);
            ImGui::Render();
        }
    }

    static ImGuiWindow* lines()
    {
        for (ImGuiWindow* window : ImGui::GetCurrentContext()->Windows)
            if (std::strstr(window->Name, "##ConsoleLines") != nullptr)
                return window;
        return nullptr;
    }

    UiState m_State;
};

} // namespace

TEST_F(ConsoleWindowTest, DrawsNothingWhileClosed)
{
    m_State.console.detached = false;
    frames(2);

    EXPECT_EQ(ImGui::FindWindowByName("Console"), nullptr);
}

TEST_F(ConsoleWindowTest, FollowsNewLinesOnceTheLogIsFull)
{
    pushLines(ConsoleLog::kCapacity);
    frames(4);
    for (int i = 0; i < 50; ++i)
        ConsoleLog::instance().push(vigil::LogLevel::Info, "two\nrows");
    frames(4);

    ASSERT_NE(lines(), nullptr);
    EXPECT_GT(lines()->ScrollMax.y, 0.0f);
    EXPECT_FLOAT_EQ(lines()->Scroll.y, lines()->ScrollMax.y);
}

TEST_F(ConsoleWindowTest, KeepsThePositionWhenTheUserScrolledUp)
{
    pushLines(500);
    frames(4);
    ASSERT_NE(lines(), nullptr);
    ImGui::SetScrollY(lines(), 100.0f);
    frames(2);
    pushLines(10);
    frames(4);

    EXPECT_FLOAT_EQ(lines()->Scroll.y, 100.0f);
}

TEST_F(ConsoleWindowTest, HidesTheLinesBelowTheChosenLevel)
{
    pushLines(500);
    m_State.console.minLevel = vigil::LogLevel::Error;
    frames(4);

    ASSERT_NE(lines(), nullptr);
    EXPECT_FLOAT_EQ(lines()->ScrollMax.y, 0.0f);
}
