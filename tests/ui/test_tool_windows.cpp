// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/RunSettings.hpp"
#include "Sortly/UiState.hpp"

#include "../../libs/ui/src/Panels/ToolWindows.hpp"

#include <imgui.h>
#include <imgui_internal.h>

#include <gtest/gtest.h>

using namespace Sortly;

namespace {

class ToolWindowsTest : public ::testing::Test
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
    }

    void TearDown() override { ImGui::DestroyContext(); }

    void frames()
    {
        for (int i = 0; i < 2; ++i)
        {
            ImGui::NewFrame();
            drawToolWindows(m_Settings, m_State, true, "Test system");
            ImGui::Render();
        }
    }

    [[nodiscard]] static bool shown(const char* title)
    {
        const ImGuiWindow* window = ImGui::FindWindowByName(title);
        return window != nullptr && window->WasActive;
    }

    RunSettings m_Settings;
    UiState     m_State;
};

} // namespace

TEST_F(ToolWindowsTest, DrawsOnlyTheOpenWindows)
{
    m_State.shortcutsOpen = true;
    frames();

    EXPECT_TRUE(shown("Keyboard shortcuts"));
    EXPECT_FALSE(shown("Settings"));
    EXPECT_FALSE(shown("About Sortly"));
}

TEST_F(ToolWindowsTest, AllThreeCanBeOpenAtOnce)
{
    m_State.settingsOpen = m_State.shortcutsOpen = m_State.aboutOpen = true;
    frames();

    EXPECT_TRUE(shown("Settings"));
    EXPECT_TRUE(shown("Keyboard shortcuts"));
    EXPECT_TRUE(shown("About Sortly"));
}
