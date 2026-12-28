// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/Timeline.hpp"
#include "Sortly/SessionManager.hpp"
#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Icons.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>
#include <imgui_internal.h>
#include <vigil/logging/log_system.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <ranges>
#include <string>
#include <vector>

using namespace Sortly;

namespace {

constexpr float kWidth = 800.0f;

class TimelineTest : public ::testing::Test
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
        io.DisplaySize = ImVec2(1280.0f, 720.0f);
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
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
        ImGui::Begin("Test", nullptr, ImGuiWindowFlags_NoDecoration);
        m_Window = ImGui::GetCurrentWindow();
        m_Start  = ImGui::GetCursorScreenPos();
        m_Timeline.draw(m_Run, m_Settings, m_State, m_Width, m_Touch, m_WithArray);
        // Measured with the fonts of a frame, which there is none of outside one.
        m_Bar    = ui::Timeline::bar(m_Width, m_Run.stepCount(), m_Touch, m_WithArray);
        m_Narrow = ui::Timeline::height(260.0f, false);
        m_Wide   = ui::Timeline::height(kWidth, false);
        m_Row    = ui::compactButtonHeight();
        m_Mode   = ui::Timeline::mode(m_Width, m_Touch, m_WithArray);
        m_Height = ui::Timeline::height(m_Width, m_Touch);
        ImGui::End();
        ImGui::Render();

        // What the application would take next.
        m_Posted.insert(m_Posted.end(), m_State.queue.begin(), m_State.queue.end());
        m_State.queue.clear();
    }

    /// The point of the bar at @p fraction of its length; past 1 is beyond its end.
    ImVec2 onBar(float fraction)
    {
        frame();
        return { m_Start.x + m_Bar.x + m_Bar.width * fraction, m_Start.y + 8.0f };
    }

    void moveTo(const ImVec2& position)
    {
        ImGui::GetIO().AddMousePosEvent(position.x, position.y);
        frame();
        frame();
    }

    void button(bool down)
    {
        ImGui::GetIO().AddMouseButtonEvent(ImGuiMouseButton_Left, down);
        frame();
        frame();
    }

    void drag(float from, float to)
    {
        const ImVec2 start = onBar(from);
        const ImVec2 end   = onBar(to);
        moveTo(start);
        button(true);
        moveTo(end);
        button(false);
    }

    [[nodiscard]] bool posted(AppCommand id) const
    {
        return std::ranges::any_of(m_Posted, [id](const Command& command) { return command.id == id; });
    }

    /// @return The step of the last Seek posted.
    [[nodiscard]] std::size_t sought() const
    {
        for (const Command& command : std::views::reverse(m_Posted))
            if (command.id == AppCommand::Seek)
                return std::stoull(command.arg);
        ADD_FAILURE() << "nothing was sought";
        return 0;
    }

    ImGuiID idOf(const char* label)
    {
        frame();
        return ImHashStr(label, 0, ImHashStr("Timeline", 0, m_Window->ID));
    }

    void press(const char* label)
    {
        ImGui::ActivateItemByID(idOf(label));
        frame();
        frame();
        frame();
    }

    /// @return Rows of pixels where the pointer is over the item, in any column.
    int rowsOver(const char* label)
    {
        const ImGuiID item = idOf(label);
        int           rows = 0;
        for (int y = 0; y < 140; ++y)
            for (int x = 8; x < static_cast<int>(m_Width) + 8; x += 6)
            {
                ImGui::GetIO().AddMousePosEvent(static_cast<float>(x), static_cast<float>(y));
                frame();
                if (ImGui::GetCurrentContext()->HoveredId == item)
                {
                    ++rows;
                    break;
                }
            }
        return rows;
    }

    SessionManager m_Sessions;
    RunSettings    m_Settings;
    RunController  m_Run{ [this](SortAlgorithmType type, const RunSettings& settings) {
        return m_Sessions.createSession(type, datasetConfig(settings.elementCount));
    } };
    UiState              m_State;
    ui::Timeline         m_Timeline;
    std::vector<Command> m_Posted;
    ImVec2               m_Start;
    ui::Timeline::Bar    m_Bar;
    float                m_Narrow = 0.0f;
    float                m_Wide   = 0.0f;
    float                m_Row    = 0.0f;
    float                m_Width  = kWidth;
    bool                 m_Touch  = false;
    bool                 m_WithArray = true;
    float                m_Height = 0.0f;
    ui::layout::DockMode m_Mode   = ui::layout::DockMode::Full;
    ImGuiWindow*         m_Window = nullptr;
};

} // namespace

TEST_F(TimelineTest, ClickingHalfwaySeeksToTheMiddleStep)
{
    build();

    drag(0.5f, 0.5f);

    const auto total = static_cast<double>(m_Run.stepCount());
    const auto pixel = total / static_cast<double>(m_Bar.width);
    EXPECT_NEAR(static_cast<double>(sought()), total / 2.0, pixel + 1.0);
    EXPECT_FALSE(posted(AppCommand::Play)); // It was not playing.
}

TEST_F(TimelineTest, DraggingWhilePlayingPausesAndResumesOnRelease)
{
    build();
    m_Run.playAll();

    drag(0.25f, 0.5f);

    ASSERT_FALSE(m_Posted.empty());
    EXPECT_EQ(m_Posted.front().id, AppCommand::Pause);
    EXPECT_EQ(m_Posted.back().id, AppCommand::Play);
}

TEST_F(TimelineTest, ReleasingAtTheEndDoesNotStartOver)
{
    build();
    m_Run.playAll();

    drag(0.5f, 1.0f);

    EXPECT_EQ(sought(), m_Run.stepCount());
    EXPECT_FALSE(posted(AppCommand::Play));
}

TEST_F(TimelineTest, WithoutRunsItPostsNothing)
{
    drag(0.25f, 0.5f);

    EXPECT_TRUE(m_Posted.empty());
}

TEST_F(TimelineTest, AWideOneIsASingleRow)
{
    build();
    frame();

    EXPECT_FLOAT_EQ(m_Wide, m_Row);
    EXPECT_GT(m_Bar.x, 0.0f); // The buttons are before the bar.
    EXPECT_LT(m_Bar.x + m_Bar.width, kWidth);
}

TEST_F(TimelineTest, ANarrowOneTakesMoreRows)
{
    frame();

    EXPECT_GT(m_Narrow, m_Wide);
}

TEST_F(TimelineTest, AWideOneShowsSpeedAndSize)
{
    m_Width = 1100.0f;
    build();
    frame();

    EXPECT_EQ(m_Mode, ui::layout::DockMode::Full);
    EXPECT_GT(rowsOver("##Speed"), 0);
    EXPECT_GT(rowsOver("##Elements"), 0);
    EXPECT_EQ(rowsOver(ICON_SLIDERS "##Playback"), 0);
}

TEST_F(TimelineTest, WithTheArraySettingsElsewhereOnlySpeedStays)
{
    m_Width = 1100.0f;
    build();
    frame();
    const float before = m_Bar.width;

    m_WithArray = false;
    frame();

    EXPECT_GT(rowsOver("##Speed"), 0);
    EXPECT_EQ(rowsOver("##Elements"), 0);
    EXPECT_EQ(rowsOver(ICON_SHUFFLE "##NewArray"), 0);
    EXPECT_GT(m_Bar.width, before);
}

TEST_F(TimelineTest, APhoneUsesTwoRowsAndFoldsSpeedAndSize)
{
    m_Width = 384.0f;
    m_Touch = true;
    build();
    frame();

    EXPECT_EQ(m_Mode, ui::layout::DockMode::TwoRows);
    EXPECT_FLOAT_EQ(m_Height, 44.0f * 2.0f + 6.0f);
    EXPECT_FLOAT_EQ(m_Bar.x, 0.0f); // The bar has a row of its own.
    EXPECT_EQ(rowsOver("##Speed"), 0);
    EXPECT_GE(rowsOver(ICON_SLIDERS "##Playback"), 44);
    EXPECT_GE(rowsOver(ICON_SHUFFLE "##NewArray"), 44); // Still on screen at the right end.
}

TEST_F(TimelineTest, TheFoldButtonOpensPlaybackSettings)
{
    m_Width = 600.0f;
    build();
    frame();
    ASSERT_EQ(m_Mode, ui::layout::DockMode::Folded);

    press(ICON_SLIDERS "##Playback");
    EXPECT_EQ(m_State.section, ui::Section::Playback);

    press(ICON_SLIDERS "##Playback");
    EXPECT_EQ(m_State.section, ui::Section::None);
}

TEST_F(TimelineTest, TheStartButtonGoesBackWithoutRebuilding)
{
    build();
    m_Run.playAll();

    press(ICON_RESET "##Reset");

    EXPECT_TRUE(posted(AppCommand::Stop));
    EXPECT_FALSE(posted(AppCommand::ResetAll));
}
