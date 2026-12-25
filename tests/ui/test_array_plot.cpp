// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/ArrayPlot.hpp"
#include "Sortly/Kit/Effects.hpp"
#include "Sortly/Theme/Palette.hpp"

#include <imgui.h>
#include <implot.h>
#include <implot_internal.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

using namespace Sortly;

namespace {

class ArrayPlotTest : public ::testing::Test
{
protected:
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
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    }

    void TearDown() override
    {
        ui::setGlow(1.0f);
        ui::palette::resetAllColors();
        ImPlot::DestroyContext();
        ImGui::DestroyContext();
    }

    /// @return What the horizontal axis spans when @p data is drawn as @p view.
    static ImPlotRange horizontalRange(const std::vector<SortValue>& data, ChartView view)
    {
        ImPlotRange range;
        ImGui::NewFrame();
        ImGui::Begin("Test");
        ui::arrayPlot("##Plot", data, {}, { .view = view }, ImVec2(400.0f, 200.0f));
        if (const ImPlotPlot* plot = ImPlot::GetPlot("##Plot"))
            range = plot->Axes[ImAxis_X1].Range;
        else
            ADD_FAILURE() << "the plot was not drawn";
        ImGui::End();
        ImGui::Render();
        return range;
    }

    /// @return The vertices that drawing @p data once for each of @p charts adds to the window.
    static std::vector<ImDrawVert> vertices(const std::vector<SortValue>& data, const ui::ArrayPlotStyle& style,
                                            int charts = 1)
    {
        std::vector<ImDrawVert> added;
        for (int frame = 0; frame < 2; ++frame) // A plot lays itself out on its second frame.
        {
            ImGui::NewFrame();
            ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
            ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
            ImGui::Begin("Test");
            const ImDrawList& list  = *ImGui::GetWindowDrawList();
            const int         first = list.VtxBuffer.Size;
            for (int i = 0; i < charts; ++i)
            {
                ImGui::PushID(i);
                ui::arrayPlot("##Plot", data, {}, style, ImVec2(600.0f, 160.0f));
                ImGui::PopID();
            }
            added.assign(list.VtxBuffer.Data + first, list.VtxBuffer.Data + list.VtxBuffer.Size);
            ImGui::End();
            ImGui::Render();
        }
        return added;
    }
};

} // namespace

TEST_F(ArrayPlotTest, TheLineGoesFromEdgeToEdge)
{
    const ImPlotRange range = horizontalRange({ 3, 1, 4, 1, 5, 9, 2, 6 }, ChartView::Lines);

    EXPECT_DOUBLE_EQ(range.Min, 0.0);
    EXPECT_DOUBLE_EQ(range.Max, 7.0);
}

TEST_F(ArrayPlotTest, BarsKeepRoomForTheirHalvesAtBothEnds)
{
    const ImPlotRange range = horizontalRange({ 3, 1, 4, 1, 5, 9, 2, 6 }, ChartView::Bars);

    EXPECT_DOUBLE_EQ(range.Min, -0.5);
    EXPECT_DOUBLE_EQ(range.Max, 7.5);
}

TEST_F(ArrayPlotTest, ALineOfOneElementStillHasAWidth)
{
    const ImPlotRange range = horizontalRange({ 3 }, ChartView::Lines);

    EXPECT_DOUBLE_EQ(range.Max - range.Min, 1.0);
}

TEST_F(ArrayPlotTest, GradientBarsAddNoVertices)
{
    const ui::ArrayPlotStyle style{ .view = ChartView::Bars };
    const std::size_t        few  = vertices(std::vector<SortValue>(32, 5), style).size();
    const std::size_t        many = vertices(std::vector<SortValue>(64, 5), style).size();

    EXPECT_EQ(many - few, 32u * 4u); // A rectangle each.
}

TEST_F(ArrayPlotTest, TheBarsFadeTowardTheirBase)
{
    ui::palette::setColor(ui::palette::Color::BarIdle, ImVec4(1.0f, 0.0f, 0.0f, 1.0f));
    ui::palette::setColor(ui::palette::Color::Clear, ImVec4(0.0f, 0.0f, 0.0f, 1.0f));

    float top      = 1e9f;
    float bottom   = -1e9f;
    int   topRed   = 0;
    int   bottomRed = 0;
    for (const ImDrawVert& vertex : vertices(std::vector<SortValue>(8, 5), { .view = ChartView::Bars }))
    {
        const auto red = static_cast<int>((vertex.col >> IM_COL32_R_SHIFT) & 0xFF);
        if (red == 0 || ((vertex.col >> IM_COL32_G_SHIFT) & 0xFF) != 0)
            continue;
        if (vertex.pos.y < top)
        {
            top    = vertex.pos.y;
            topRed = red;
        }
        if (vertex.pos.y > bottom)
        {
            bottom    = vertex.pos.y;
            bottomRed = red;
        }
    }

    ASSERT_GT(topRed, 0);
    EXPECT_LT(bottomRed, topRed);
}

TEST_F(ArrayPlotTest, TheLineFillFadesTowardTheBase)
{
    ui::palette::setColor(ui::palette::Color::BarIdle, ImVec4(1.0f, 0.0f, 0.0f, 1.0f));

    float bottom      = -1e9f;
    int   bottomAlpha = 255;
    for (const ImDrawVert& vertex : vertices(std::vector<SortValue>(8, 5),
                                             { .view = ChartView::Lines, .filledLines = true }))
    {
        if (((vertex.col >> IM_COL32_R_SHIFT) & 0xFF) != 255 || ((vertex.col >> IM_COL32_G_SHIFT) & 0xFF) != 0)
            continue;
        if (vertex.pos.y > bottom)
        {
            bottom      = vertex.pos.y;
            bottomAlpha = static_cast<int>(vertex.col >> IM_COL32_A_SHIFT);
        }
    }

    EXPECT_LT(bottomAlpha, 20); // Almost gone where it meets the axis.
}

TEST_F(ArrayPlotTest, FourLargeChartsFitTheWebLimit)
{
    ui::setGlow(1.9f);
    const std::vector<SortValue> data(1024, 5);

    for (const ChartView view : { ChartView::Bars, ChartView::Lines, ChartView::Heatmap })
        EXPECT_LT(vertices(data, { .view = view, .filledLines = true }, 4).size(), 65'536u);
}
