// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Menu.hpp"

#include "Sortly/Theme/UiTheme.hpp"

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
        // The app always has fonts: without them a font scope pushes nothing, and an
        // unbalanced one would go unnoticed.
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

    // View and Themes are enough to drive the bar: the last header is Themes.
    std::vector<ui::Menu> m_Menus = [] {
        auto menus = ui::buildMenus({ .themes = { "Dark", "Light" } });
        menus.erase(menus.begin() + 2, menus.end());
        return menus;
    }();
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
    EXPECT_EQ(m_State.queue[0].id, AppCommand::TogglePreview);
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

TEST_F(MenuTest, TheMenuButtonListsEveryMenuInOnePopup)
{
    const auto buttonFrame = [this] {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(400.0f, 600.0f));
        ImGui::Begin("Test");
        ImGui::SetCursorScreenPos(ImVec2(300.0f, 20.0f)); // The popup opens leftwards.
        ui::drawMenuButton(m_Menus, m_State, ImVec2(34.0f, 32.0f));
        ImGui::End();
        ImGui::Render();
    };
    const auto buttonClick = [&](const ImVec2& at) {
        ImGuiIO& io = ImGui::GetIO();
        io.AddMousePosEvent(at.x, at.y);
        buttonFrame();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        buttonFrame();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        buttonFrame();
    };

    buttonFrame();
    buttonClick(ImVec2(317.0f, 36.0f));

    const ImGuiContext& context = *ImGui::GetCurrentContext();
    ASSERT_EQ(context.OpenPopupStack.Size, 1);
    buttonFrame(); // The popup sizes itself on its first frame.
    buttonFrame();

    // The last row is the last option of Themes.
    const ImGuiWindow* popup = context.OpenPopupStack[0].Window;
    buttonClick(ImVec2(popup->Pos.x + 40.0f,
                       popup->Pos.y + popup->Size.y - popup->WindowPadding.y - ImGui::GetFontSize() * 0.5f));

    ASSERT_EQ(m_State.queue.size(), 1u);
    EXPECT_EQ(m_State.queue[0].id, AppCommand::ImportTheme);
}

TEST_F(MenuTest, TheMenuButtonCentersItsIconWhateverThePadding)
{
    // The icon is the last text in the window, so its four corners end the vertex buffer.
    const auto iconCorner = [this](float padding) {
        ImGui::NewFrame();
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(padding, padding));
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(400.0f, 600.0f));
        ImGui::Begin("Test", nullptr, ImGuiWindowFlags_NoDecoration);
        ImGui::SetCursorScreenPos(ImVec2(300.0f, 20.0f));
        ui::drawMenuButton(m_Menus, m_State, ImVec2(34.0f, 32.0f));
        const ImVector<ImDrawVert>& vertices = ImGui::GetWindowDrawList()->VtxBuffer;
        const ImVec2 corner = vertices[vertices.Size - 4].pos;
        ImGui::End();
        ImGui::PopStyleVar();
        ImGui::Render();
        return corner;
    };

    iconCorner(0.0f); // The window is hidden on its first frame.
    const ImVec2 bare   = iconCorner(0.0f);
    const ImVec2 padded = iconCorner(14.0f); // More than the button has room for.

    EXPECT_FLOAT_EQ(padded.x, bare.x);
    EXPECT_FLOAT_EQ(padded.y, bare.y);
}

TEST_F(MenuTest, ADisabledOptionPostsNothingAndSaysWhy)
{
    m_Menus = { { .label = "Tools",
                  .items = { { .label          = "Dev Tools",
                               .command        = { .id = AppCommand::ToggleConsole, .arg = {} },
                               .disabledReason = "Work in progress", }, }, }, };
    frame();
    click(m_LastHeader);
    ASSERT_EQ(ImGui::GetCurrentContext()->OpenPopupStack.Size, 1);
    const ImGuiWindow* popup = ImGui::GetCurrentContext()->OpenPopupStack[0].Window;
    frame();

    click(ImVec2(popup->Pos.x + 40.0f, popup->Pos.y + popup->WindowPadding.y + ImGui::GetFontSize() * 0.5f));

    EXPECT_TRUE(m_State.queue.empty());

    // The pointer stays on the row, and the tooltip waits for it to rest there.
    for (int i = 0; i < 40; ++i)
        frame();
    const ImGuiWindow* tooltip = ImGui::FindWindowByName("##Tooltip_00");
    ASSERT_NE(tooltip, nullptr);
    EXPECT_TRUE(tooltip->Active);
}
