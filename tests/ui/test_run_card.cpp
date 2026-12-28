// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/RunCard.hpp"
#include "Sortly/Kit/Effects.hpp"
#include "Sortly/SessionManager.hpp"
#include "Sortly/Theme/Palette.hpp"

#include <vigil/logging/log_system.h>

#include <imgui.h>
#include <imgui_internal.h>
#include <implot.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstring>
#include <vector>

using namespace Sortly;

namespace {

constexpr ImVec2 kCardSize(300.0f, 300.0f);

class RunCardTest : public ::testing::Test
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
        ui::drawRunCard(m_Run, m_Visual, m_Chart, m_CardSize, m_Figures);
        ImGui::End();
        ImGui::Render();
    }

    /// @return True if anything on screen has the color of a best value.
    bool drawsSuccessColor()
    {
        drawnVertices();
        const ImU32 success = ui::palette::getColorU32(ui::palette::Color::Success);
        for (const ImDrawList* list : ImGui::GetDrawData()->CmdLists)
            for (const ImDrawVert& vertex : list->VtxBuffer)
                if (vertex.col == success)
                    return true;
        return false;
    }

    void moveTo(const ImVec2& position)
    {
        ImGui::GetIO().AddMousePosEvent(position.x, position.y);
        frame();
        frame();
    }

    ChartSettings m_Chart;
    const RunVisual* m_Visual = nullptr;
    const ui::CardFigures* m_Figures = nullptr;

    int drawnVertices()
    {
        frame();
        frame();
        return ImGui::GetDrawData()->TotalVtxCount;
    }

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

TEST_F(RunCardTest, AStateThatDoesNotFitBesideTheTitleBecomesADotWithATooltip)
{
    m_CardSize.x = 170.0f;
    pointAtState();
    EXPECT_TRUE(tooltipShown());
}

TEST_F(RunCardTest, AStateThatFitsIsWrittenOutAndNeedsNoTooltip)
{
    pointAtState();
    EXPECT_FALSE(tooltipShown());
}

TEST_F(RunCardTest, TheStateShowsHowFarItIs)
{
    EXPECT_EQ(ui::cardState(Sortly::Run{}, nullptr), "Computing"); // No session yet.

    auto recording        = std::make_shared<SortRecording>();
    recording->initial    = { 4, 1, 3, 2 };
    recording->operations.assign(4, SortOperation{ .type = SortOperationType::Compare, .indexA = 0, .indexB = 1 });
    ASSERT_TRUE(m_Run.playback.load(recording));
    EXPECT_EQ(ui::cardState(m_Run, nullptr), "Ready");

    m_Run.playback.stepForward();
    EXPECT_EQ(ui::cardState(m_Run, nullptr), "Paused 25%");

    m_Run.playback.play();
    EXPECT_EQ(ui::cardState(m_Run, nullptr), "Running 25%");

    m_Run.error = RunError::NoData;
    EXPECT_EQ(ui::cardState(m_Run, nullptr), "Error");
}

TEST_F(RunCardTest, ACardWithoutFiguresShowsNoStatistics)
{
    m_CardSize = ImVec2(560.0f, 400.0f); // Room to spare, where a column of figures used to go.
    drawnVertices();

    for (const ImGuiWindow* window : ImGui::GetCurrentContext()->Windows)
        EXPECT_EQ(std::strstr(window->Name, "##Figures"), nullptr) << window->Name;
}

TEST_F(RunCardTest, ACardWithFiguresShowsThemUnderThePlot)
{
    const std::vector<RunStats> all(1, SortStatistics{});
    const ui::CardFigures       figures{ .all = all };
    m_Figures = &figures;
    drawnVertices();

    const bool shown = std::ranges::any_of(ImGui::GetCurrentContext()->Windows, [](const ImGuiWindow* window) {
        return window->WasActive && std::strstr(window->Name, "##Figures") != nullptr;
    });
    EXPECT_TRUE(shown);
}

TEST_F(RunCardTest, ANarrowCardGivesItsFiguresTwoRows)
{
    ImGui::NewFrame(); // Measured with the fonts of a frame.
    const float narrow = ui::cardFiguresHeight(200.0f);
    const float wide   = ui::cardFiguresHeight(500.0f);
    ImGui::EndFrame();

    EXPECT_GT(narrow, wide);
}

TEST_F(RunCardTest, TheBestFigureOfTheComparisonIsMarked)
{
    const std::vector<RunStats> all{ SortStatistics{ .comparisons = 1 }, SortStatistics{ .comparisons = 2 } };
    const ui::CardFigures       figures{ .all = all, .index = 0 };
    m_Figures = &figures;

    EXPECT_TRUE(drawsSuccessColor());
}

TEST_F(RunCardTest, FiguresOfARunThatIsNotReadyAreDrawnWithoutMarks)
{
    const std::vector<RunStats> all(2, std::nullopt);
    const ui::CardFigures       figures{ .all = all, .index = 1 };
    m_Figures = &figures;

    EXPECT_FALSE(drawsSuccessColor());
}

TEST_F(RunCardTest, NoFigureIsMarkedWhileAnotherRunIsStillMissing)
{
    const std::vector<RunStats> all{ SortStatistics{ .comparisons = 1 }, std::nullopt };
    const ui::CardFigures       figures{ .all = all, .index = 0 };
    m_Figures = &figures;

    EXPECT_FALSE(drawsSuccessColor());
}

TEST_F(RunCardTest, ACardTooShortForItsFiguresLeavesTheRoomToThePlot)
{
    const std::vector<RunStats> all(1, SortStatistics{});
    const ui::CardFigures       figures{ .all = all };
    m_Figures  = &figures;
    m_CardSize = ImVec2(300.0f, 120.0f); // A phone held sideways.
    drawnVertices();

    for (const ImGuiWindow* window : ImGui::GetCurrentContext()->Windows)
        EXPECT_EQ(std::strstr(window->Name, "##Figures"), nullptr) << window->Name;
}

TEST_F(RunCardTest, FilledLinesCoverTheAreaUnderTheLine)
{
    m_Chart.view      = ChartView::Lines;
    const int outline = drawnVertices();

    m_Chart.filledLines = true;
    EXPECT_GT(drawnVertices(), outline);
}

TEST_F(RunCardTest, TheHeatmapOutlinesTheElementsInPlay)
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

TEST_F(RunCardTest, DownsamplingDrawsFewerElements)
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

TEST_F(RunCardTest, ACardThatIsAppearingDrawsWhatHasEnteredSoFar)
{
    RunVisual appearing;
    appearing.reveal.start({}, std::vector<float>(16, 1.0f));
    ui::setGlow(0.0f); // Vertices stand for elements here, and a halo would add its own.

    for (const ChartView view : { ChartView::Bars, ChartView::Heatmap })
    {
        m_Chart.view = view;
        m_Visual     = nullptr;
        const int full = drawnVertices();

        m_Visual = &appearing;
        EXPECT_LT(drawnVertices(), full) << static_cast<int>(view);
    }
    ui::setGlow(1.0f);
}

TEST_F(RunCardTest, TheHaloIsNotCutAtTheBottomOfTheCards)
{
    // Cards that fill their area: what spills out of them must not be clipped by it.
    float windowClip = 0.0f;
    float haloClip   = 0.0f;
    for (int i = 0; i < 2; ++i)
    {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(600.0f, 500.0f));
        ImGui::Begin("Test");
        ImGui::BeginChild("Cards", m_CardSize);
        ImDrawList& list = *ImGui::GetWindowDrawList();
        windowClip       = list.GetClipRectMax().y;
        ui::drawRunCard(m_Run, m_Visual, m_Chart, m_CardSize);
        haloClip = 0.0f;
        for (const ImDrawCmd& command : list.CmdBuffer)
            if (command.ElemCount > 0)
                haloClip = std::max(haloClip, command.ClipRect.w);
        ImGui::EndChild();
        ImGui::End();
        ImGui::Render();
    }

    EXPECT_GT(haloClip, windowClip);
}

TEST_F(RunCardTest, ACardScrolledHalfAwayPaintsNothingUnderTheCards)
{
    // What sits under the cards (the legend) is drawn first, so a spill would cover it.
    float windowClip = 0.0f;
    float paintClip  = 0.0f;
    for (int i = 0; i < 2; ++i)
    {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(600.0f, 500.0f));
        ImGui::Begin("Test");
        ImGui::BeginChild("Cards", ImVec2(m_CardSize.x, m_CardSize.y * 0.5f));
        ImDrawList& list = *ImGui::GetWindowDrawList();
        windowClip       = list.GetClipRectMax().y;
        ui::drawRunCard(m_Run, m_Visual, m_Chart, m_CardSize);
        paintClip = 0.0f;
        for (const ImDrawCmd& command : list.CmdBuffer)
            if (command.ElemCount > 0)
                paintClip = std::max(paintClip, command.ClipRect.w);
        ImGui::EndChild();
        ImGui::End();
        ImGui::Render();
    }

    EXPECT_LE(paintClip, windowClip);
}
