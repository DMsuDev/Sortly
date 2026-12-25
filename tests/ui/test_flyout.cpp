// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Flyout.hpp"

#include <imgui.h>
#include <imgui_internal.h>

#include <gtest/gtest.h>

using namespace Sortly;
using Sortly::ui::layout::FlyoutSide;

namespace {

class FlyoutTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ImGui::CreateContext();
        ImGuiIO& io    = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.DisplaySize = ImVec2(800.0f, 360.0f);
        unsigned char* pixels = nullptr;
        int width  = 0;
        int height = 0;
        io.Fonts->AddFontDefault();
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    }

    void TearDown() override { ImGui::DestroyContext(); }

    /// One frame of the workspace, with a button under where the window opens, and the window.
    void frame(int page)
    {
        ImGui::GetIO().DeltaTime = 1.0f / 60.0f;
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
        ImGui::Begin("Workspace", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBringToFrontOnFocus);
        ImGui::SetCursorScreenPos(ImVec2(80.0f, 30.0f));
        if (ImGui::Button("Below", ImVec2(200.0f, 40.0f)))
            ++m_Below;
        ImGui::End();

        m_Drawn = 0;
        m_Veiled = m_Flyout.draw(page, m_Place, m_Animate, [this](int drawn) {
            ++m_Drawn;
            m_LastPage = drawn;
            if (ImGui::Button("Go", ImVec2(200.0f, 40.0f)))
                ++m_Presses;
            m_Button = ImGui::GetItemRectMin();
            for (int i = 0; i < m_Lines; ++i)
                ImGui::TextUnformatted("line");
        }) || m_Veiled;
        ImGui::Render();
    }

    void frames(int page, int count)
    {
        for (int i = 0; i < count; ++i)
            frame(page);
    }

    void click(int page, const ImVec2& at)
    {
        ImGuiIO& io = ImGui::GetIO();
        io.AddMousePosEvent(at.x, at.y);
        frame(page);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        frame(page);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        frame(page);
    }

    [[nodiscard]] static const ImGuiWindow* window() { return ImGui::FindWindowByName("##Test"); }

    ui::Flyout        m_Flyout{ "##Test" };
    ui::Flyout::Place m_Place{ .side    = FlyoutSide::Left,
                               .bounds  = { .x = 70.0f, .y = 20.0f, .w = 600.0f, .h = 300.0f },
                               .anchorY = 30.0f,
                               .width   = 312.0f, };
    bool   m_Animate  = true;
    bool   m_Veiled   = false;
    int    m_Lines    = 2;
    int    m_Drawn    = 0;
    int    m_LastPage = 0;
    int    m_Presses  = 0;
    int    m_Below    = 0;
    ImVec2 m_Button;
};

} // namespace

TEST_F(FlyoutTest, DrawsNothingWhileClosed)
{
    frames(0, 3);

    EXPECT_FALSE(m_Flyout.visible());
    EXPECT_EQ(m_Drawn, 0);
}

TEST_F(FlyoutTest, KeepsDrawingThePageWhileItCloses)
{
    frames(1, 30);

    frame(0);
    EXPECT_TRUE(m_Flyout.visible());
    EXPECT_EQ(m_Drawn, 1);
    EXPECT_EQ(m_LastPage, 1);

    frames(0, 30);
    EXPECT_FALSE(m_Flyout.visible());
    EXPECT_EQ(m_Drawn, 0);
}

TEST_F(FlyoutTest, AClosingWindowTakesNoClicks)
{
    frames(1, 30);
    const ImVec2 at(m_Button.x + 20.0f, m_Button.y + 10.0f);

    frame(0);
    click(0, at);

    EXPECT_EQ(m_Presses, 0);
    EXPECT_EQ(m_Below, 1); // It went through to what was behind.
}

TEST_F(FlyoutTest, SwitchingPagesFastEndsOnTheLastOne)
{
    frame(1);
    frame(2);
    frame(3);
    frames(3, 30);

    EXPECT_TRUE(m_Flyout.visible());
    EXPECT_EQ(m_Drawn, 1);
    EXPECT_EQ(m_LastPage, 3);
}

TEST_F(FlyoutTest, ItSlidesInFromItsSide)
{
    frames(1, 2);

    EXPECT_LT(window()->Pos.x, 70.0f);
    frames(1, 30);
    EXPECT_FLOAT_EQ(window()->Pos.x, 70.0f);
}

TEST_F(FlyoutTest, WithoutAnimationItOpensAtOnce)
{
    m_Animate = false;

    frames(1, 2); // The first one measures the content.

    EXPECT_FLOAT_EQ(window()->Pos.x, 70.0f);
    frame(0);
    EXPECT_FALSE(m_Flyout.visible());
}

TEST_F(FlyoutTest, TallContentScrollsInsideTheBounds)
{
    m_Lines = 40;

    frames(1, 30);

    EXPECT_FLOAT_EQ(window()->Size.y, m_Place.bounds.h);
    bool scrolls = false;
    for (const ImGuiWindow* child : ImGui::GetCurrentContext()->Windows)
        if (child->RootWindow == window() && child != window())
            scrolls = scrolls || child->ScrollMax.y > 0.0f;
    EXPECT_TRUE(scrolls);
}

TEST_F(FlyoutTest, PressingTheVeilAsksToClose)
{
    m_Place.veil = true;
    frames(1, 30);
    ASSERT_FALSE(m_Veiled);

    click(1, ImVec2(750.0f, 340.0f));

    EXPECT_TRUE(m_Veiled);
    EXPECT_EQ(m_Below, 0);
}

// An opaque child background would paint a flat rectangle over the window's shade.
TEST_F(FlyoutTest, ThePageLeavesTheWindowsBackgroundVisible)
{
    ImGui::GetStyle().Colors[ImGuiCol_ChildBg] = ImVec4(1.0f, 0.0f, 1.0f, 1.0f);

    frames(1, 30);

    int painted = 0;
    for (const ImGuiWindow* each : ImGui::GetCurrentContext()->Windows)
        if (each->RootWindow == window())
            for (const ImDrawVert& vertex : each->DrawList->VtxBuffer)
                painted += (vertex.col & ~IM_COL32_A_MASK) == (IM_COL32(255, 0, 255, 0)) ? 1 : 0;
    EXPECT_EQ(painted, 0);
}
