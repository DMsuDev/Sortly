// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/RunCard.hpp"
#include "Sortly/SessionManager.hpp"

#include <vigil/logging/log_system.h>

#include <imgui.h>
#include <imgui_internal.h>
#include <implot.h>

#include <gtest/gtest.h>

using namespace Sortly;
using Sortly::ui::statsFitBeside;

namespace {

// Narrow enough for the statistics to be behind the footer button.
constexpr ImVec2 kCardSize(300.0f, 300.0f);

class RunCardStatsButtonTest : public ::testing::Test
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
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

        m_Run.session = m_Sessions.createSession(SortAlgorithmType::BubbleSort, DataSetConfig{ .count = 16 }).session;
    }

    void TearDown() override
    {
        ImPlot::DestroyContext();
        ImGui::DestroyContext();
    }

    void frame()
    {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(600.0f, 500.0f));
        ImGui::Begin("Test");
        ui::drawRunCard(0, m_Run, m_Visual, m_Chart, m_CardSize);
        ImGui::End();
        ImGui::Render();
    }

    void moveTo(const ImVec2& position)
    {
        ImGui::GetIO().AddMousePosEvent(position.x, position.y);
        frame();
        frame();
    }

    void click()
    {
        ImGui::GetIO().AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        frame();
        ImGui::GetIO().AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        frame();
        frame();
    }

    /// The only item of a narrow card that reacts to the pointer in its bottom right corner.
    bool moveToStatsButton()
    {
        // Upwards from just under the card to its middle, 4 px at a time.
        for (int step = 0; step < 40; ++step)
        {
            moveTo(ImVec2(kCardSize.x - 30.0f, kCardSize.y + 20.0f - 4.0f * static_cast<float>(step)));
            const ImGuiContext& context = *ImGui::GetCurrentContext();
            if (context.HoveredIdPreviousFrame != 0)
                return true;
        }
        return false;
    }

    ChartSettings m_Chart;
    const RunVisual* m_Visual = nullptr;

    int drawnVertices()
    {
        frame();
        frame();
        return ImGui::GetDrawData()->TotalVtxCount;
    }

    static bool popupOpen() { return !ImGui::GetCurrentContext()->OpenPopupStack.empty(); }

    static bool tooltipShown()
    {
        for (const ImGuiWindow* window : ImGui::GetCurrentContext()->Windows)
            if (window->WasActive && (window->Flags & ImGuiWindowFlags_Tooltip) != 0)
                return true;
        return false;
    }

    /// Points at the right end of the card's title row, where its state is.
    void pointAtState()
    {
        frame();
        moveTo(ImVec2(ImGui::GetStyle().WindowPadding.x + m_CardSize.x - 19.0f, 47.0f));
        for (int i = 0; i < 60; ++i) // The tooltip waits a short delay before it appears.
            frame();
    }

    ImVec2         m_CardSize = kCardSize;
    SessionManager m_Sessions;
    Sortly::Run    m_Run;
};

} // namespace

TEST(RunCardTest, ARoomyCardShowsItsStatisticsBesideThePlot)
{
    EXPECT_TRUE(statsFitBeside(ImVec2(500.0f, 260.0f)));
}

TEST(RunCardTest, ANarrowCardPutsItsStatisticsBehindAButton)
{
    // The plot would be left with about 200 px next to the column.
    EXPECT_FALSE(statsFitBeside(ImVec2(330.0f, 260.0f)));
}

TEST(RunCardTest, AShortCardPutsItsStatisticsBehindAButton)
{
    // The column would be cut before its last row.
    EXPECT_FALSE(statsFitBeside(ImVec2(500.0f, 160.0f)));
}

TEST_F(RunCardStatsButtonTest, AStateThatDoesNotFitBesideTheTitleBecomesADotWithATooltip)
{
    m_CardSize.x = 170.0f;
    pointAtState();
    EXPECT_TRUE(tooltipShown());
}

TEST_F(RunCardStatsButtonTest, AStateThatFitsIsWrittenOutAndNeedsNoTooltip)
{
    pointAtState();
    EXPECT_FALSE(tooltipShown());
}

TEST_F(RunCardStatsButtonTest, HoveringShowsTheStatisticsUntilThePointerLeaves)
{
    frame();
    ASSERT_TRUE(moveToStatsButton());

    // The tooltip waits a short delay before it appears.
    for (int i = 0; i < 60; ++i)
        frame();
    EXPECT_TRUE(tooltipShown());

    moveTo(ImVec2(500.0f, 400.0f));
    frame();
    EXPECT_FALSE(tooltipShown());
}

TEST_F(RunCardStatsButtonTest, ClickingKeepsTheStatisticsOpenUntilAClickElsewhere)
{
    frame();
    ASSERT_TRUE(moveToStatsButton());
    click();
    EXPECT_TRUE(popupOpen());

    moveTo(ImVec2(500.0f, 400.0f));
    EXPECT_TRUE(popupOpen());

    click();
    EXPECT_FALSE(popupOpen());
}

TEST_F(RunCardStatsButtonTest, FilledLinesCoverTheAreaUnderTheLine)
{
    m_Chart.view      = ChartView::Lines;
    const int outline = drawnVertices();

    m_Chart.filledLines = true;
    EXPECT_GT(drawnVertices(), outline);
}

TEST_F(RunCardStatsButtonTest, TheHeatmapOutlinesTheElementsInPlay)
{
    auto recording     = std::make_shared<SortRecording>();
    recording->initial = { 4, 1, 3, 2 };
    recording->operations = { SortOperation{ .type = SortOperationType::Compare, .indexA = 0, .indexB = 1 } };
    ASSERT_TRUE(m_Run.playback.load(recording));

    RunVisual visual;
    visual.motion.update(m_Run.playback, 0.0f, 0.0f, false);
    visual.fade.reset(visual.motion.size());
    m_Visual     = &visual;
    m_Chart.view = ChartView::Heatmap;
    const int idle = drawnVertices();

    visual.fade.update(0, ElementState::Compare, 1.0f, 0.1f, false);
    EXPECT_GT(drawnVertices(), idle);
}

TEST_F(RunCardStatsButtonTest, DownsamplingDrawsFewerElements)
{
    auto recording = std::make_shared<SortRecording>();
    recording->initial.assign(64, 1);
    recording->operations = { SortOperation{ .type = SortOperationType::Compare, .indexA = 0, .indexB = 1 } };
    ASSERT_TRUE(m_Run.playback.load(recording));

    m_Chart.view   = ChartView::Heatmap;
    const int full = drawnVertices();

    m_Chart.downsample = 4;
    EXPECT_LT(drawnVertices(), full);
}

TEST_F(RunCardStatsButtonTest, ACountThatDoesNotFitIsShortenedAndATimeNeverIs)
{
    ImGui::NewFrame(); // Text is measured with the current font.
    const SortStatistics stats{ .reads = 1'547'716, .computeTimeMs = 240.14 };

    EXPECT_EQ(ui::fittedMetric(stats, Metric::Reads, 1000.0f), "1,547,716");
    EXPECT_EQ(ui::fittedMetric(stats, Metric::Reads, 1.0f), "1.55M");
    EXPECT_EQ(ui::fittedMetric(stats, Metric::ComputeTime, 1.0f), "240.14");
    ImGui::EndFrame();
}

TEST_F(RunCardStatsButtonTest, ACardThatIsAppearingDrawsWhatHasEnteredSoFar)
{
    RunVisual appearing;
    appearing.reveal.start({}, std::vector<float>(16, 1.0f));

    for (const ChartView view : { ChartView::Bars, ChartView::Heatmap })
    {
        m_Chart.view = view;
        m_Visual     = nullptr;
        const int full = drawnVertices();

        m_Visual = &appearing;
        EXPECT_LT(drawnVertices(), full) << static_cast<int>(view);
    }
}
