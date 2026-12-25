// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "../../libs/ui/src/Panels/Sections/Sections.hpp"

#include "Sortly/Model/RunComparison.hpp"
#include "Sortly/SessionManager.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <sortrace/algorithms/registry.hpp>
#include <vigil/logging/log_system.h>

#include <imgui.h>
#include <imgui_internal.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <initializer_list>
#include <string>
#include <vector>

using namespace Sortly;

namespace {

namespace palette = ui::palette;

constexpr float kWidth  = 312.0f;
constexpr float kHeight = 2000.0f; // Nothing scrolls, so every item can be reached.

class SectionsUiTest : public ::testing::Test
{
protected:
    // Sessions log, and Vigil asserts in Debug when it is not initialized.
    static void SetUpTestSuite() { vigil::LogSystem::Init({ .Main = { .Name = "SortlyTests" } }); }
    static void TearDownTestSuite() { vigil::LogSystem::Shutdown(); }

    void SetUp() override
    {
        ImGui::CreateContext();
        ImGuiIO& io    = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.DisplaySize = ImVec2(800.0f, kHeight);
        unsigned char* pixels = nullptr;
        int width  = 0;
        int height = 0;
        ui::fonts::Body = ui::fonts::Label = io.Fonts->AddFontDefault();
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    }

    void TearDown() override
    {
        ui::fonts::Body = ui::fonts::Label = nullptr;
        ImGui::DestroyContext();
    }

    void build()
    {
        m_Run.requestStart(m_Settings);
        do
            m_Run.update(0.0f);
        while (m_Run.computing());
    }

    void frame()
    {
        UiContext ctx{ .settings = m_Settings, .run = m_Run, .visuals = m_Visuals, .state = m_State,
                       .width = kWidth, .height = kHeight, .compact = m_Compact,
                       .systemName = "Test system", .canFullscreen = true, };
        ImGui::NewFrame();
        // NewFrame() drops the flag without a backend that has viewports, so it is faked here.
        if (m_Viewports)
            ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(kWidth, kHeight));
        ImGui::Begin("Test", nullptr, ImGuiWindowFlags_NoDecoration);
        m_Window = ImGui::GetCurrentWindow();
        drawSection(m_Section, ctx);
        ImGui::End();
        ImGui::Render();
    }

    void frames(int count)
    {
        for (int i = 0; i < count; ++i)
            frame();
    }

    /// The id of an item, given the strings pushed to reach it.
    ImGuiID id(std::initializer_list<std::string> path)
    {
        frames(2);
        ImGuiID seed = m_Window->ID;
        for (const std::string& part : path)
            seed = ImHashStr(part.c_str(), 0, seed);
        return seed;
    }

    /// Presses an item as the keyboard would, which ignores whether it is disabled: see click().
    void press(std::initializer_list<std::string> path)
    {
        ImGui::ActivateItemByID(id(path));
        frames(3);
    }

    /// Rows of pixels where the pointer is over the item, and the last of them.
    std::pair<int, float> rowsOver(ImGuiID item, float x)
    {
        int   rows = 0;
        float last = 0.0f;
        for (int y = 0; y < 700; ++y)
        {
            ImGui::GetIO().AddMousePosEvent(x, static_cast<float>(y));
            frame();
            if (ImGui::GetCurrentContext()->HoveredId == item)
            {
                ++rows;
                last = static_cast<float>(y);
            }
        }
        return { rows, last };
    }

    /// Where an enabled item is, to click it later, when it may not be.
    ImVec2 placeOf(std::initializer_list<std::string> path, float x)
    {
        const auto [rows, y] = rowsOver(id(path), x);
        EXPECT_GT(rows, 0);
        return { x, y };
    }

    void click(const ImVec2& at)
    {
        ImGuiIO& io = ImGui::GetIO();
        io.AddMousePosEvent(at.x, at.y);
        frames(2);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        frames(2);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        frames(2);
    }

    /// Ctrl+clicks the slider and types a value into it.
    void type(const char* slider, const char* value)
    {
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigMacOSXBehaviors = false; // Ctrl stays Ctrl on every platform.
        const auto [rows, y] = rowsOver(id({ slider }), 150.0f);
        ASSERT_GT(rows, 0) << "no slider " << slider;

        io.AddKeyEvent(ImGuiMod_Ctrl, true);
        io.AddMousePosEvent(150.0f, y);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        frames(2);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        io.AddKeyEvent(ImGuiMod_Ctrl, false);
        frames(2);

        io.AddInputCharactersUTF8(value);
        frames(2);
        io.AddKeyEvent(ImGuiKey_Enter, true);
        frames(2);
        io.AddKeyEvent(ImGuiKey_Enter, false);
        frames(2);
    }

    /// Lines of text drawn in @p color.
    int linesIn(palette::Color color)
    {
        frames(2);
        const ImU32 wanted = ImGui::ColorConvertFloat4ToU32(palette::getColor(color));
        std::vector<float> heights;
        for (const ImDrawVert& vertex : m_Window->DrawList->VtxBuffer)
            if (vertex.col == wanted)
                heights.push_back(vertex.pos.y);
        std::ranges::sort(heights);

        int   lines = 0;
        float start = -1000.0f;
        for (const float y : heights)
            if (y - start > 13.0f) // Taller than the default font: another line.
            {
                ++lines;
                start = y;
            }
        return lines;
    }

    /// Separate pieces of text drawn in @p color: a table has several of them on one line.
    int textsIn(palette::Color color)
    {
        frames(2);
        const ImU32 wanted = ImGui::ColorConvertFloat4ToU32(palette::getColor(color));
        std::vector<ImVec2> points;
        for (const ImDrawVert& vertex : m_Window->DrawList->VtxBuffer)
            if (vertex.col == wanted)
                points.push_back(vertex.pos);

        std::vector<ImRect> texts;
        for (std::size_t glyph = 0; glyph + 4 <= points.size(); glyph += 4) // A quad each.
        {
            ImRect box(points[glyph], points[glyph]);
            for (std::size_t corner = 1; corner < 4; ++corner)
                box.Add(points[glyph + corner]);
            box.Expand(ImVec2(4.0f, 0.0f)); // Half the widest space between two glyphs of a figure.
            // The pieces this glyph joins become one.
            for (std::size_t i = texts.size(); i-- > 0;)
                if (texts[i].Overlaps(box))
                {
                    box.Add(texts[i]);
                    texts.erase(texts.begin() + static_cast<std::ptrdiff_t>(i));
                }
            texts.push_back(box);
        }
        return static_cast<int>(texts.size());
    }

    [[nodiscard]] bool posted(AppCommand command) const
    {
        return std::ranges::contains(m_State.queue, command, &Command::id);
    }

    [[nodiscard]] static std::string algorithm(std::size_t index)
    {
        return std::string(sortrace::algorithms()[index].meta.name);
    }

    [[nodiscard]] static SortAlgorithmType typeOf(std::size_t index) { return sortrace::algorithms()[index].type; }

    SessionManager m_Sessions;
    RunSettings    m_Settings;
    RunController  m_Run{ [this](SortAlgorithmType type, const RunSettings& settings) {
        return m_Sessions.createSession(type, datasetConfig(settings.elementCount));
    } };
    RunVisuals   m_Visuals;
    UiState      m_State;
    ui::Section  m_Section = ui::Section::Algorithms;
    bool         m_Compact = false;
    bool         m_Viewports = false;
    ImGuiWindow* m_Window  = nullptr;
};

} // namespace

TEST_F(SectionsUiTest, TogglingTheOpenSectionClosesIt)
{
    m_State.toggleSection(ui::Section::Results);
    EXPECT_EQ(m_State.section, ui::Section::Results);

    m_State.toggleSection(ui::Section::Results);
    EXPECT_EQ(m_State.section, ui::Section::None);

    m_State.toggleSection(ui::Section::Menu);
    EXPECT_EQ(m_State.section, ui::Section::Menu);
    EXPECT_EQ(m_State.lastSection, ui::Section::Results);
}

TEST_F(SectionsUiTest, ChoosingAnAlgorithmRebuildsTheRuns)
{
    press({ algorithm(1), "##Chip" });

    EXPECT_TRUE(m_Settings.isSelected(typeOf(1)));
    EXPECT_TRUE(posted(AppCommand::ResetAll));
}

TEST_F(SectionsUiTest, WithFourChosenTheRestAreDisabled)
{
    const ImVec2 fifth = placeOf({ algorithm(RunSettings::kMaxSlots), "##Chip" }, 150.0f);
    for (std::size_t i = 1; i < RunSettings::kMaxSlots; ++i)
        ASSERT_TRUE(m_Settings.toggle(typeOf(i)));

    click(fifth);
    EXPECT_TRUE(ImGui::GetCurrentContext()->HoveredIdIsDisabled); // Not just refused by the settings.
    EXPECT_EQ(m_Settings.algorithms.size(), RunSettings::kMaxSlots);
    EXPECT_FALSE(m_Settings.isSelected(typeOf(RunSettings::kMaxSlots)));
    EXPECT_TRUE(m_State.queue.empty());

    press({ algorithm(1), "##Chip" }); // A chosen one can still be released.
    EXPECT_EQ(m_Settings.algorithms.size(), RunSettings::kMaxSlots - 1);
}

TEST_F(SectionsUiTest, ResultsMarkEveryBestValue)
{
    m_Settings.toggle(typeOf(1));
    build();
    m_Section = ui::Section::Results;

    std::vector<RunStats> stats;
    for (const Sortly::Run& run : m_Run.runs()) // Test::Run hides the model.
        stats.emplace_back(run.session->getStatistics());
    int best = 0;
    for (const Metric metric : kMetrics)
        for (std::size_t i = 0; i < stats.size(); ++i)
            best += isBest(stats, i, metric) ? 1 : 0;

    EXPECT_EQ(textsIn(palette::Color::Success), best);
    EXPECT_EQ(linesIn(palette::Color::Warning), 1); // The trophy.
}

// Named once each, in a table: a list per metric ran off the window.
TEST_F(SectionsUiTest, ResultsOfFourAlgorithmsFitWithoutScrolling)
{
    for (std::size_t i = 1; i < RunSettings::kMaxSlots; ++i)
        ASSERT_TRUE(m_Settings.toggle(typeOf(i)));
    build();
    m_Section = ui::Section::Results;
    frames(2);

    EXPECT_LT(m_Window->DC.CursorMaxPos.y - m_Window->DC.CursorStartPos.y, 380.0f);
}

TEST_F(SectionsUiTest, ResultsOfOneAlgorithmNameNoWinner)
{
    build();
    m_Section = ui::Section::Results;

    EXPECT_EQ(linesIn(palette::Color::Success), 0);
    EXPECT_EQ(linesIn(palette::Color::Warning), 0);
}

TEST_F(SectionsUiTest, AppearanceChoosesTheGlow)
{
    m_Section = ui::Section::Appearance;

    press({ "Intense" });
    EXPECT_EQ(m_Settings.glow, GlowLevel::Intense);

    press({ "Subtle" });
    EXPECT_EQ(m_Settings.glow, GlowLevel::Subtle);
}

TEST_F(SectionsUiTest, AppearanceOffersFillOnlyForLines)
{
    m_Section = ui::Section::Appearance;

    press({ "##FilledLines" });
    EXPECT_FALSE(m_Settings.chart.filledLines);
    press({ "##Gap" });
    EXPECT_FALSE(m_Settings.chart.gap);

    m_Settings.chart.view = ChartView::Lines;
    press({ "##FilledLines" });
    EXPECT_TRUE(m_Settings.chart.filledLines);
    press({ "##Gap" });
    EXPECT_FALSE(m_Settings.chart.gap); // Not offered, so it stays.
}

TEST_F(SectionsUiTest, TheDetailFactorsPickWhatIsDrawn)
{
    m_Section               = ui::Section::Appearance;
    m_Settings.elementCount = 1024;

    press({ "x4" });
    EXPECT_EQ(m_Settings.chart.downsample, 4);
}

TEST_F(SectionsUiTest, FactorsThatWouldDrawTooFewAreDisabled)
{
    m_Section               = ui::Section::Appearance;
    m_Settings.elementCount = 1024;
    const float column      = (kWidth - 16.0f) / 5.0f; // Five factors between the window paddings.
    const ImVec2 last       = placeOf({ "x16" }, 8.0f + column * 4.5f);

    m_Settings.elementCount = 64;
    click(last); // It would draw 4 elements.
    EXPECT_EQ(m_Settings.chart.downsample, 1);
}

TEST_F(SectionsUiTest, SpeedAndSizeTakeTwoLowRows)
{
    m_Section = ui::Section::Playback;
    m_Compact = true;

    const auto [rows, last] = rowsOver(id({ "##Elements" }), 200.0f);

    EXPECT_LT(last, 80.0f); // No title, and each name sits beside its slider.
    EXPECT_GE(rows, 24);    // Still enough to hit with a finger.
}

TEST_F(SectionsUiTest, ATypedArraySizeStaysInRange)
{
    m_Section = ui::Section::Playback;

    type("##Elements", "100000");
    EXPECT_EQ(m_Settings.elementCount, RunSettings::kMaxElements);
    EXPECT_TRUE(posted(AppCommand::ResetAll));

    type("##Elements", "0");
    EXPECT_EQ(m_Settings.elementCount, RunSettings::kMinElements);
}

TEST_F(SectionsUiTest, TheMenuOpensASection)
{
    m_Compact       = true;
    m_Section       = ui::Section::Menu;
    m_State.section = ui::Section::Menu;

    press({ "Results", "##Row" });

    EXPECT_EQ(m_State.section, ui::Section::Results);
    EXPECT_EQ(m_State.lastSection, ui::Section::Results);
}

TEST_F(SectionsUiTest, TheDesktopMenuListsOnlyWhatTheRailDoesNot)
{
    m_Section         = ui::Section::Menu;
    m_State.section   = ui::Section::Menu;
    m_State.railShown = 4;

    press({ "Results", "##Row" });
    EXPECT_EQ(m_State.section, ui::Section::Menu);

    press({ "About Sortly", "##Row" });
    EXPECT_EQ(m_State.section, ui::Section::About);
}

TEST_F(SectionsUiTest, ACompactSectionGoesBackToTheMenu)
{
    m_State.section = ui::Section::Algorithms;

    press({ "##Back" });
    EXPECT_EQ(m_State.section, ui::Section::Algorithms); // The rail is there: no way back to show.

    m_Compact = true;
    press({ "##Back" });
    EXPECT_EQ(m_State.section, ui::Section::Menu);
}

TEST_F(SectionsUiTest, TheTitleSitsBesideTheBackButton)
{
    m_Compact                      = true;
    ImGui::GetStyle().FramePadding = ImVec2(12.0f, 10.0f); // As roomy as the themes of the app.

    const auto [rows, last] = rowsOver(id({ "##Back" }), 24.0f);
    const float buttonMiddle = last - static_cast<float>(rows - 1) * 0.5f;

    float top    = 1000.0f;
    float bottom = 0.0f;
    const ImVec2 white = ImGui::GetIO().Fonts->TexUvWhitePixel;
    for (const ImDrawVert& vertex : m_Window->DrawList->VtxBuffer)
    {
        const bool text = vertex.uv.x != white.x || vertex.uv.y != white.y;
        if (!text || vertex.pos.x < 60.0f || vertex.pos.x > 200.0f || vertex.pos.y > buttonMiddle + 20.0f)
            continue;
        top    = std::min(top, vertex.pos.y);
        bottom = std::max(bottom, vertex.pos.y);
    }

    EXPECT_NEAR((top + bottom) * 0.5f, buttonMiddle, 2.5f);
}

TEST_F(SectionsUiTest, CompactRowsAreEasyToTouch)
{
    m_Compact = true;
    EXPECT_GE(rowsOver(id({ algorithm(0), "##Chip" }), 150.0f).first, 44);
    EXPECT_GE(rowsOver(id({ "##Back" }), 24.0f).first, 44);

    m_Section = ui::Section::Menu;
    EXPECT_GE(rowsOver(id({ "Results", "##Row" }), 150.0f).first, 44);

    m_Section               = ui::Section::Appearance;
    m_Settings.elementCount = 1024;
    EXPECT_GE(rowsOver(id({ "x1" }), 24.0f).first, 44);
    EXPECT_GE(rowsOver(id({ "##Gap" }), 150.0f).first, 44);
}

TEST_F(SectionsUiTest, TheConsoleDetachesOnlyWhereItCan)
{
    m_Section       = ui::Section::Console;
    m_State.section = ui::Section::Console;

    press({ "##Detach" });
    EXPECT_FALSE(m_State.console.detached); // One window only: there is nowhere to take it.

    m_Viewports = true;
    press({ "##Detach" });
    EXPECT_TRUE(m_State.console.detached);
    EXPECT_EQ(m_State.section, ui::Section::None);
}

TEST_F(SectionsUiTest, ACountThatDoesNotFitIsShortenedAndATimeNeverIs)
{
    ImGui::NewFrame(); // Text is measured with the current font.
    const SortStatistics stats{ .reads = 1'547'716, .computeTimeMs = 240.14 };

    EXPECT_EQ(fittedMetric(stats, Metric::Reads, 1000.0f), "1,547,716");
    EXPECT_EQ(fittedMetric(stats, Metric::Reads, 1.0f), "1.55M");
    EXPECT_EQ(fittedMetric(stats, Metric::ComputeTime, 1.0f), "240.14");
    ImGui::EndFrame();
}
