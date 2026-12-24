// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/ToolWindow.hpp"

#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>
#include <imgui_internal.h>

#include <gtest/gtest.h>

#include <cstring>

using namespace Sortly;

namespace {

class ToolWindowTest : public ::testing::Test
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
        // With real fonts an unbalanced font scope is detected.
        ui::fonts::Body = ui::fonts::Label = io.Fonts->AddFontDefault();
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    }

    void TearDown() override
    {
        ui::fonts::Body = ui::fonts::Label = nullptr;
        ImGui::DestroyContext();
    }

    void frame()
    {
        ImGui::NewFrame();
        {
            const ui::ToolWindow window("Console", m_Open, ImVec2(400.0f, 300.0f), m_State);
            m_Visible = static_cast<bool>(window);
        }
        ImGui::Render();
        if ((ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) != 0)
            ImGui::UpdatePlatformWindows();
    }

    /// Lets windows have a system window of their own, faked: nothing is created.
    static void giveWindowsTheirOwn(bool systemFrame)
    {
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
        io.BackendFlags |= ImGuiBackendFlags_PlatformHasViewports | ImGuiBackendFlags_RendererHasViewports;
        io.ConfigViewportsNoDecoration = !systemFrame;

        ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
        platform.Platform_CreateWindow       = [](ImGuiViewport* viewport) { viewport->PlatformHandle = viewport; };
        platform.Platform_DestroyWindow      = [](ImGuiViewport* viewport) { viewport->PlatformHandle = nullptr; };
        platform.Platform_ShowWindow         = [](ImGuiViewport*) {};
        platform.Platform_SetWindowPos       = [](ImGuiViewport*, ImVec2) {};
        platform.Platform_GetWindowPos       = [](ImGuiViewport* viewport) { return viewport->Pos; };
        platform.Platform_SetWindowSize      = [](ImGuiViewport*, ImVec2) {};
        platform.Platform_GetWindowSize      = [](ImGuiViewport* viewport) { return viewport->Size; };
        platform.Platform_SetWindowFocus     = [](ImGuiViewport*) {};
        platform.Platform_GetWindowFocus     = [](ImGuiViewport*) { return true; };
        platform.Platform_GetWindowMinimized = [](ImGuiViewport*) { return false; };
        platform.Platform_SetWindowTitle     = [](ImGuiViewport*, const char*) {};

        ImGuiPlatformMonitor monitor;
        monitor.MainSize = monitor.WorkSize = ImVec2(1920.0f, 1080.0f);
        platform.Monitors.push_back(monitor);
        ImGui::GetMainViewport()->PlatformHandle = ImGui::GetMainViewport();
    }

    /// @return How far below the top of the window its content starts.
    [[nodiscard]] static float headerHeight()
    {
        for (const ImGuiWindow* child : ImGui::GetCurrentContext()->Windows)
            if (std::strstr(child->Name, "##Body") != nullptr)
                return child->Pos.y - window()->Pos.y;
        ADD_FAILURE() << "the window has no body";
        return -1.0f;
    }

    void click(const ImVec2& at)
    {
        ImGuiIO& io = ImGui::GetIO();
        io.AddMousePosEvent(at.x, at.y);
        frame();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        frame();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        frame();
    }

    [[nodiscard]] static ImGuiWindow* window() { return ImGui::FindWindowByName("Console"); }

    UiState m_State;
    bool    m_Open    = true;
    bool    m_Visible = false;
};

} // namespace

TEST_F(ToolWindowTest, ClosesFromTheButtonInItsCorner)
{
    frame();
    ASSERT_NE(window(), nullptr);
    EXPECT_TRUE(m_Visible);

    click(ImVec2(window()->Pos.x + window()->Size.x - 20.0f, window()->Pos.y + 16.0f));

    EXPECT_FALSE(m_Open);
}

TEST_F(ToolWindowTest, AHiddenWindowStaysBalanced)
{
    frame();
    window()->HiddenFramesCanSkipItems = 2; // As when minimized: Begin() returns false.
    frame();

    EXPECT_FALSE(m_Visible);
    EXPECT_TRUE(m_Open);
    frame(); // An unmatched Begin or font push would assert here or above.
}

TEST_F(ToolWindowTest, OpensCentredOverTheMainWindow)
{
    frame();

    EXPECT_FLOAT_EQ(window()->Pos.x, (1280.0f - 400.0f) * 0.5f);
    EXPECT_FLOAT_EQ(window()->Pos.y, (720.0f - 300.0f) * 0.5f);
}

TEST_F(ToolWindowTest, AWindowOfItsOwnDrawsItsHeader)
{
    giveWindowsTheirOwn(false);
    for (int i = 0; i < 3; ++i)
        frame();

    EXPECT_NE(window()->Viewport, ImGui::GetMainViewport());
    EXPECT_GT(headerHeight(), 0.0f);
    ImGui::DestroyPlatformWindows();
}

TEST_F(ToolWindowTest, WithASystemFrameItDrawsNoHeader)
{
    giveWindowsTheirOwn(true);
    for (int i = 0; i < 3; ++i)
        frame();

    EXPECT_NE(window()->Viewport, ImGui::GetMainViewport());
    EXPECT_FLOAT_EQ(headerHeight(), 0.0f);
    ImGui::DestroyPlatformWindows();
}
