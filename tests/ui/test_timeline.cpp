// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/Timeline.hpp"
#include "Sortly/SessionManager.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>
#include <vigil/logging/log_system.h>

#include <gtest/gtest.h>

#include <algorithm>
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
        m_Start = ImGui::GetCursorScreenPos();
        m_Timeline.draw(m_Run, m_Settings, m_State, kWidth, 0.0f);
        // Measured with the fonts of a frame, which there is none of outside one.
        m_Bar    = ui::Timeline::barWidth(kWidth, m_Run.stepCount());
        m_Narrow = ui::Timeline::height(260.0f, 0.0f);
        m_Wide   = ui::Timeline::height(kWidth, 0.0f);
        m_Legend = ui::Timeline::height(kWidth, kWidth);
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
        return { m_Start.x + m_Bar * fraction, m_Start.y + 8.0f };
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
        for (auto it = m_Posted.rbegin(); it != m_Posted.rend(); ++it)
            if (it->id == AppCommand::Seek)
                return std::stoull(it->arg);
        ADD_FAILURE() << "nothing was sought";
        return 0;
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
    float                m_Bar    = 0.0f;
    float                m_Narrow = 0.0f;
    float                m_Wide   = 0.0f;
    float                m_Legend = 0.0f;
};

} // namespace

TEST_F(TimelineTest, ClickingHalfwaySeeksToTheMiddleStep)
{
    build();

    drag(0.5f, 0.5f);

    const auto total = static_cast<double>(m_Run.stepCount());
    const auto pixel = total / static_cast<double>(m_Bar);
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

TEST_F(TimelineTest, ANarrowOneTakesMoreRows)
{
    frame();

    EXPECT_GT(m_Narrow, m_Wide);
    EXPECT_GT(m_Legend, m_Wide);
}
