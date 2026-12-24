// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/ArrayPlot.hpp"

#include <imgui.h>
#include <implot.h>
#include <implot_internal.h>

#include <gtest/gtest.h>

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
