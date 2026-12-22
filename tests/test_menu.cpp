// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Menu.hpp"

#include <imgui.h>
#include <imgui_internal.h>

#include <gtest/gtest.h>

using namespace Sortly;

namespace {

class MenuTest : public ::testing::Test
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

    void frame()
    {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(400.0f, 300.0f));
        ImGui::Begin("Test", nullptr, ImGuiWindowFlags_MenuBar);
        ImGui::BeginMenuBar();
        ui::drawMenus(m_Menus, m_State);
        // With every menu closed the last item is the last header.
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        m_LastHeader     = ImVec2((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
        ImGui::EndMenuBar();
        ImGui::End();
        ImGui::Render();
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

    std::vector<ui::Menu> m_Menus = ui::buildMenus({ .themes = { "Dark", "Light" } });
    UiState               m_State;
    ImVec2                m_LastHeader;
};

} // namespace

TEST_F(MenuTest, PostsTheCommandOfTheClickedOption)
{
    frame();
    click(m_LastHeader); // Opens Themes.

    const ImGuiContext& context = *ImGui::GetCurrentContext();
    ASSERT_EQ(context.OpenPopupStack.Size, 1);
    const ImGuiWindow* popup = context.OpenPopupStack[0].Window;
    ASSERT_NE(popup, nullptr);
    frame(); // The popup sizes itself on its first frame.

    click(ImVec2(popup->Pos.x + 40.0f, popup->Pos.y + popup->WindowPadding.y + ImGui::GetFontSize() * 0.5f));

    ASSERT_EQ(m_State.queue.size(), 1u);
    EXPECT_EQ(m_State.queue[0].id, AppCommand::ApplyTheme);
    EXPECT_EQ(m_State.queue[0].arg, "Dark");
}

TEST_F(MenuTest, HoveringAnotherHeaderSwitchesMenus)
{
    frame();
    const ImVec2 themes = m_LastHeader;
    click(themes);
    ASSERT_EQ(ImGui::GetCurrentContext()->OpenPopupStack.Size, 1);

    ImGui::GetIO().AddMousePosEvent(20.0f, themes.y); // Over View, without clicking.
    frame();
    frame();
    frame();

    const ImGuiContext& context = *ImGui::GetCurrentContext();
    ASSERT_EQ(context.OpenPopupStack.Size, 1);
    const ImGuiWindow* popup = context.OpenPopupStack[0].Window;
    click(ImVec2(popup->Pos.x + 40.0f, popup->Pos.y + popup->WindowPadding.y + ImGui::GetFontSize() * 0.5f));

    ASSERT_EQ(m_State.queue.size(), 1u);
    EXPECT_EQ(m_State.queue[0].id, AppCommand::ToggleSmoothMotion);
}

TEST_F(MenuTest, EscapeClosesTheOpenMenu)
{
    frame();
    click(m_LastHeader);
    ASSERT_EQ(ImGui::GetCurrentContext()->OpenPopupStack.Size, 1);

    ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape, true);
    frame();
    frame();

    EXPECT_EQ(ImGui::GetCurrentContext()->OpenPopupStack.Size, 0);
}
