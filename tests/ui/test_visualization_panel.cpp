// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "../../libs/ui/src/Panels/VisualizationPanel.hpp"
#include "Sortly/SessionManager.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"
#include "Sortly/Widgets/ArrayPlot.hpp"
#include "Sortly/Widgets/RunCard.hpp"

#include <imgui.h>
#include <imgui_internal.h>
#include <implot.h>
#include <vigil/logging/log_system.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstring>
#include <vector>

using namespace Sortly;

namespace {

class VisualizationPanelTest : public ::testing::Test
{
protected:
    // Sessions log, and Vigil asserts in Debug when it is not initialized.
    static void SetUpTestSuite() { vigil::LogSystem::Init({ .Main = { .Name = "SortlyTests" } }); }
    static void TearDownTestSuite() { vigil::LogSystem::Shutdown(); }

    void SetUp() override
    {
        ImGui::CreateContext();
        ImPlot::CreateContext();
        ImGuiIO& io    = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.DisplaySize = ImVec2(1280.0f, 720.0f);
        unsigned char* pixels = nullptr;
        int width  = 0;
        int height = 0;
        ui::fonts::Body = ui::fonts::Label = ui::fonts::Heading = io.Fonts->AddFontDefault();
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

        m_Run.requestStart(m_Settings);
        m_Run.update(0.0f);
    }

    void TearDown() override
    {
        ui::fonts::Body = ui::fonts::Label = ui::fonts::Heading = nullptr;
        ImPlot::DestroyContext();
        ImGui::DestroyContext();
    }

    /// @return True if the panel itself, outside its cards, has something of the hottest heat color.
    bool showsTheColorScale(float width)
    {
        for (int i = 0; i < 3; ++i)
        {
            UiContext ctx{ .settings = m_Settings, .run = m_Run, .visuals = m_Visuals, .state = m_State,
                           .width = width, .height = 600.0f, };
            ImGui::NewFrame();
            ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
            ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
            ImGui::Begin("Test", nullptr, ImGuiWindowFlags_NoDecoration);
            m_Panel.draw(ctx);
            ImGui::End();
            ImGui::Render();
        }

        const ImU32 hottest = ui::palette::getColorU32(ui::palette::Color::HeatHigh);
        for (const ImGuiWindow* window : ImGui::GetCurrentContext()->Windows)
        {
            if (std::strstr(window->Name, "Visualization") == nullptr || std::strstr(window->Name, "##Cards") != nullptr)
                continue;
            return std::ranges::any_of(window->DrawList->VtxBuffer,
                                       [hottest](const ImDrawVert& vertex) { return vertex.col == hottest; });
        }
        ADD_FAILURE() << "the panel was not drawn";
        return false;
    }

    /// @return True if the legend is drawn, and all of it below the cards.
    bool legendIsBelowTheCards()
    {
        showsTheColorScale(1000.0f); // Draws the frames.

        const ImU32 comparing = ImGui::ColorConvertFloat4ToU32(ui::operationColor(sortrace::OperationType::Compare));
        const ImGuiWindow* panel = nullptr;
        const ImGuiWindow* cards = nullptr;
        for (const ImGuiWindow* window : ImGui::GetCurrentContext()->Windows)
        {
            const bool inCards = std::strstr(window->Name, "##Cards") != nullptr;
            if (!panel && !inCards && std::strstr(window->Name, "Visualization") != nullptr)
                panel = window;
            if (!cards && inCards)
                cards = window;
        }
        if (!panel || !cards)
        {
            ADD_FAILURE() << "the panel was not drawn";
            return false;
        }

        bool drawn = false;
        for (const ImDrawVert& vertex : panel->DrawList->VtxBuffer)
        {
            if (vertex.col != comparing)
                continue;
            if (vertex.pos.y < cards->Pos.y + cards->Size.y)
                return false;
            drawn = true;
        }
        return drawn;
    }

    /// Draws a compact panel and returns how tall each of its cards is.
    std::vector<float> compactCardHeights(float panelHeight = 600.0f)
    {
        for (int i = 0; i < 3; ++i)
        {
            UiContext ctx{ .settings = m_Settings, .run = m_Run, .visuals = m_Visuals, .state = m_State,
                           .width = 390.0f, .height = panelHeight, .compact = true, };
            ImGui::NewFrame();
            ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
            ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
            ImGui::Begin("Test", nullptr, ImGuiWindowFlags_NoDecoration);
            m_Panel.draw(ctx);
            ImGui::End();
            ImGui::Render();
        }

        std::vector<float> heights;
        for (const ImGuiWindow* window : ImGui::GetCurrentContext()->Windows)
            // The figures of a card are a child of it, so their name has its own in front.
            if (window->WasActive && std::strstr(window->Name, "/Card_") != nullptr &&
                std::strstr(window->Name, "##Figures") == nullptr)
                heights.push_back(window->Size.y);
        return heights;
    }

    SessionManager m_Sessions;
    RunSettings    m_Settings;
    RunController  m_Run{ [this](SortAlgorithmType type, const RunSettings& settings) {
        return m_Sessions.createSession(type, datasetConfig(settings.elementCount));
    } };
    RunVisuals         m_Visuals;
    UiState            m_State;
    VisualizationPanel m_Panel;
};

} // namespace

TEST_F(VisualizationPanelTest, TheHeatmapShowsItsColorScale)
{
    EXPECT_FALSE(showsTheColorScale(1000.0f));

    m_Settings.chart.view = ChartView::Heatmap;
    EXPECT_TRUE(showsTheColorScale(1000.0f));
}

TEST_F(VisualizationPanelTest, TheColorScaleIsDroppedWhereItDoesNotFit)
{
    m_Settings.chart.view = ChartView::Heatmap;

    EXPECT_FALSE(showsTheColorScale(400.0f));
}

TEST_F(VisualizationPanelTest, TheLegendSitsBelowTheCards)
{
    EXPECT_TRUE(legendIsBelowTheCards());
}

TEST_F(VisualizationPanelTest, OnAPhoneOneCardFillsTheRoomAndMoreKeepTheirHeight)
{
    const std::vector<float> one = compactCardHeights();
    ASSERT_EQ(one.size(), 1u);
    EXPECT_GT(one.front(), 500.0f);

    m_Settings.toggle(SortAlgorithmType::MergeSort);
    m_Settings.toggle(SortAlgorithmType::HeapSort);
    m_Run.requestStart(m_Settings);
    m_Run.update(0.0f);

    const std::vector<float> three = compactCardHeights();
    ASSERT_EQ(three.size(), 3u);
    ImGui::NewFrame(); // Measured with the fonts of a frame.
    const float figures = ui::cardFiguresHeight(390.0f);
    ImGui::EndFrame();
    for (const float height : three)
        EXPECT_FLOAT_EQ(height, 240.0f + figures); // The figures come on top of the plot.
}

TEST_F(VisualizationPanelTest, ALandscapePhoneShowsAWholeCard)
{
    m_Settings.toggle(SortAlgorithmType::MergeSort);
    m_Run.requestStart(m_Settings);
    m_Run.update(0.0f);

    const std::vector<float> heights = compactCardHeights(230.0f);
    ASSERT_EQ(heights.size(), 2u);
    for (const float height : heights)
        EXPECT_LT(height, 230.0f); // The legend takes some of it.
}
