// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/ChartControls.hpp"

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
        ImGui::SetCursorPos(ImVec2(400.0f, 30.0f)); // At the right, as in the app: the options hang leftwards.
        m_Button = ImGui::GetCursorScreenPos();
        ui::drawChartControls(m_Chart);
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
        click(ImVec2(m_Button.x + 5.0f, m_Button.y + 5.0f));
    }

    /// The top left corner of the open popup's content, where its first option is.
    static ImVec2 firstOption()
    {
        const ImGuiWindow* popup = ImGui::GetCurrentContext()->OpenPopupStack.back().Window;
        return { popup->Pos.x + popup->WindowPadding.x + 5.0f, popup->Pos.y + popup->WindowPadding.y + 5.0f };
    }

    static bool popupOpen() { return !ImGui::GetCurrentContext()->OpenPopupStack.empty(); }

    ChartSettings m_Chart;
    ImVec2        m_Button;
};

} // namespace

TEST_F(ChartControlsTest, TheButtonOpensTheOptions)
{
    EXPECT_GT(ui::chartControlsWidth(), 0.0f);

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
