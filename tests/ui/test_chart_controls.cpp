// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/ChartControls.hpp"
#include "Sortly/Kit/Buttons.hpp"

#include <imgui.h>
#include <imgui_internal.h>

#include <gtest/gtest.h>

using namespace Sortly;

namespace {

class ChartControlsTest : public ::testing::Test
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
        ImGui::SetNextWindowSize(ImVec2(600.0f, 500.0f));
        ImGui::Begin("Test");
        ImGui::SetCursorPos(ImVec2(300.0f, 30.0f));
        m_Start  = ImGui::GetCursorScreenPos();
        m_Height = ui::compactButtonHeight();
        m_Width  = ui::viewSelectorWidth(false, m_Height);
        ui::drawViewSelector(m_Chart, false, m_Height);
        ImGui::End();
        ImGui::Render();
    }

    void click(const ImVec2& position)
    {
        ImGuiIO& io = ImGui::GetIO();
        io.AddMousePosEvent(position.x, position.y);
        frame();
        frame();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        frame();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        frame();
        frame();
    }

    void clickSegment(float fraction)
    {
        frame();
        click(ImVec2(m_Start.x + m_Width * fraction, m_Start.y + 5.0f));
    }

    ChartSettings m_Chart;
    ImVec2        m_Start;
    float         m_Width = 0.0f;
    float         m_Height = 0.0f;
};

} // namespace

TEST_F(ChartControlsTest, TheSelectorChangesTheView)
{
    clickSegment(0.83f);
    EXPECT_EQ(m_Chart.view, ChartView::Heatmap);

    clickSegment(0.5f);
    EXPECT_EQ(m_Chart.view, ChartView::Lines);

    clickSegment(0.17f);
    EXPECT_EQ(m_Chart.view, ChartView::Bars);
}

TEST_F(ChartControlsTest, NamingTheViewsTakesMoreRoomThanTheirIcons)
{
    frame();
    ImGui::NewFrame();
    EXPECT_GT(ui::viewSelectorWidth(true, m_Height), ui::viewSelectorWidth(false, m_Height));
    ImGui::EndFrame();
}

TEST_F(ChartControlsTest, TheSelectorIsAsTallAsAsked)
{
    frame();
    ImGui::NewFrame();
    ImGui::Begin("Test");
    const float top = ImGui::GetCursorScreenPos().y;
    ui::drawViewSelector(m_Chart, false, 44.0f);
    EXPECT_FLOAT_EQ(ImGui::GetItemRectMin().y, top);
    EXPECT_FLOAT_EQ(ImGui::GetItemRectSize().y, 44.0f);
    EXPECT_FLOAT_EQ(ImGui::GetItemRectSize().x, 44.0f);
    ImGui::End();
    ImGui::EndFrame();
}
