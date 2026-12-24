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
        ImGui::SetCursorPos(ImVec2(300.0f, 30.0f)); // At the right, as in the app: the options hang leftwards.
        m_Start = ImGui::GetCursorScreenPos();
        m_Width = ui::chartControlsWidth(false);
        m_Side  = ui::compactButtonHeight();
        ui::drawChartControls(m_Chart, m_Count, false);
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

    void openOptions()
    {
        frame();
        click(ImVec2(m_Start.x + m_Width - 5.0f, m_Start.y + 5.0f));
    }

    /// A segment of the view selector, which takes everything left of the options button.
    void clickSegment(float fraction)
    {
        frame();
        click(ImVec2(m_Start.x + (m_Width - m_Side) * fraction, m_Start.y + 5.0f));
    }

    /// The top left corner of the open popup's content, where its first option is.
    static ImVec2 firstOption()
    {
        const ImGuiWindow* popup = ImGui::GetCurrentContext()->OpenPopupStack.back().Window;
        return { popup->Pos.x + popup->WindowPadding.x + 5.0f, popup->Pos.y + popup->WindowPadding.y + 5.0f };
    }

    static bool popupOpen() { return !ImGui::GetCurrentContext()->OpenPopupStack.empty(); }

    /// The factors of the Downsample row, the last one of the options, which spans them.
    void clickFactor(std::size_t index)
    {
        const ImGuiWindow* popup = ImGui::GetCurrentContext()->OpenPopupStack.back().Window;
        const float width = popup->Size.x - popup->WindowPadding.x * 2.0f;
        click(ImVec2(popup->Pos.x + popup->WindowPadding.x + width * (static_cast<float>(index) + 0.5f) / 5.0f,
                     popup->Pos.y + popup->Size.y - popup->WindowPadding.y - 5.0f));
    }

    ChartSettings m_Chart;
    int           m_Count = 1024;
    ImVec2        m_Start;
    float         m_Width = 0.0f;
    float         m_Side  = 0.0f;
};

} // namespace

TEST_F(ChartControlsTest, TheButtonOpensTheOptions)
{
    openOptions();

    EXPECT_TRUE(popupOpen());
}

TEST_F(ChartControlsTest, NoGapTogglesTheSpaceBetweenBarsAndStaysOpen)
{
    openOptions();
    ASSERT_TRUE(popupOpen());

    click(firstOption());
    EXPECT_FALSE(m_Chart.barGap);
    EXPECT_TRUE(popupOpen());

    click(firstOption());
    EXPECT_TRUE(m_Chart.barGap);
}

TEST_F(ChartControlsTest, TheSelectorChangesTheView)
{
    clickSegment(0.83f);
    EXPECT_EQ(m_Chart.view, ChartView::Heatmap);

    clickSegment(0.5f);
    EXPECT_EQ(m_Chart.view, ChartView::Lines);

    clickSegment(0.17f);
    EXPECT_EQ(m_Chart.view, ChartView::Bars);
}

TEST_F(ChartControlsTest, TheHeatmapHasItsOwnGapOption)
{
    m_Chart.view = ChartView::Heatmap;
    openOptions();
    ASSERT_TRUE(popupOpen());

    click(firstOption());
    EXPECT_FALSE(m_Chart.heatmapGap);
    EXPECT_TRUE(m_Chart.barGap);
}

TEST_F(ChartControlsTest, LinesOfferTheirOwnOption)
{
    m_Chart.view = ChartView::Lines;
    openOptions();
    ASSERT_TRUE(popupOpen());

    click(firstOption());
    EXPECT_TRUE(m_Chart.filledLines);
    EXPECT_TRUE(m_Chart.barGap);
}

TEST_F(ChartControlsTest, NamingTheViewsTakesMoreRoomThanTheirIcons)
{
    frame();
    ImGui::NewFrame();
    EXPECT_GT(ui::chartControlsWidth(true), ui::chartControlsWidth(false));
    ImGui::EndFrame();
}

TEST_F(ChartControlsTest, TheControlsStayLevelOnALineRaisedBesideText)
{
    frame();
    ImGui::NewFrame();
    ImGui::Begin("Test");
    ImGui::TextUnformatted("Title");
    ImGui::SameLine();
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 6.0f);
    const float top = ImGui::GetCursorScreenPos().y;
    ui::drawChartControls(m_Chart, m_Count, false);
    EXPECT_FLOAT_EQ(ImGui::GetItemRectMin().y, top); // The options button, the last of them.
    ImGui::End();
    ImGui::EndFrame();
}

TEST_F(ChartControlsTest, TheOptionsPickTheDownsampleFactor)
{
    openOptions();
    ASSERT_TRUE(popupOpen());

    clickFactor(2);
    EXPECT_EQ(m_Chart.downsample, 4);
    EXPECT_TRUE(popupOpen());
}

TEST_F(ChartControlsTest, FactorsThatWouldDrawTooFewAreDisabled)
{
    m_Count = 64;
    openOptions();
    ASSERT_TRUE(popupOpen());

    clickFactor(4); // x16 would draw 4 elements.
    EXPECT_EQ(m_Chart.downsample, 1);

    clickFactor(2);
    EXPECT_EQ(m_Chart.downsample, 4);
}
