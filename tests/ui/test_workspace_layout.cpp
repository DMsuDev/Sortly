// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/WorkspaceLayout.hpp"
#include "Sortly/SessionManager.hpp"

#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>
#include <imgui_internal.h>

#include <gtest/gtest.h>

#include <memory>
#include <string_view>

using namespace Sortly;

namespace {

struct Placement
{
    ImVec2 position;
    ImVec2 size;
};

/// Records where the workspace asked it to draw.
class RecordingPanel final : public IPanel
{
public:
    explicit RecordingPanel(Placement& placement) : m_Placement(placement) {}

    void draw(UiContext& ctx) override
    {
        m_Placement = { .position = ImGui::GetCursorScreenPos(), .size = ImVec2(ctx.width, ctx.height) };
        ImGui::Dummy(m_Placement.size);
    }

private:
    Placement& m_Placement;
};

class WorkspaceLayoutTest : public ::testing::Test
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
        // The app always has fonts: without them a font scope pushes nothing, and an
        // unbalanced one would go unnoticed.
        ui::fonts::Body = ui::fonts::Label = io.Fonts->AddFontDefault();
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    }

    void TearDown() override
    {
        ui::fonts::Body = ui::fonts::Label = nullptr;
        ImGui::DestroyContext();
    }

    SessionManager m_Sessions;
    RunSettings    m_Settings;
    RunController  m_Run{ [this](SortAlgorithmType type, const RunSettings& settings) {
        return m_Sessions.createSession(type, DataSetConfig{ .count = settings.elementCount });
    } };
    RunVisuals m_Visuals;
    UiState    m_State;
};

} // namespace

TEST_F(WorkspaceLayoutTest, GivesEachPanelItsSolvedPlaceAndSize)
{
    Placement column;
    Placement fill;
    ui::layout::WorkspaceLayout workspace;
    workspace.add(std::make_unique<RecordingPanel>(column), { .region = ui::layout::Region::Left, .width = 260.0f });
    workspace.add(std::make_unique<RecordingPanel>(fill), { .region = ui::layout::Region::Fill });

    UiContext ctx{ .settings = m_Settings, .run = m_Run, .visuals = m_Visuals, .state = m_State };
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("Test");
    workspace.draw(ctx);
    ImGui::End();
    ImGui::Render();

    EXPECT_FLOAT_EQ(column.position.x, 12.0f);
    EXPECT_FLOAT_EQ(column.position.y, 12.0f);
    EXPECT_FLOAT_EQ(column.size.x, 260.0f);
    EXPECT_FLOAT_EQ(column.size.y, 696.0f);
    EXPECT_FLOAT_EQ(fill.position.x, 286.0f);
    EXPECT_FLOAT_EQ(fill.size.x, 982.0f);
}

TEST_F(WorkspaceLayoutTest, NarrowWindowDrawsTheActiveTabAndSwitchesFromTheTabBar)
{
    ImGui::GetIO().DisplaySize = ImVec2(390.0f, 700.0f);

    Placement first;
    Placement second;
    ui::layout::WorkspaceLayout workspace;
    workspace.add(std::make_unique<RecordingPanel>(first), { .region = ui::layout::Region::Fill, .tab = "One" });
    workspace.add(std::make_unique<RecordingPanel>(second),
                  { .region = ui::layout::Region::Left, .width = 260.0f, .tab = "Two" });

    UiContext ctx{ .settings = m_Settings, .run = m_Run, .visuals = m_Visuals, .state = m_State };
    const auto frame = [&] {
        first  = {};
        second = {};
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
        ImGui::Begin("Test");
        workspace.draw(ctx);
        ImGui::End();
        ImGui::Render();
    };

    frame();
    EXPECT_TRUE(ctx.compact);
    EXPECT_FLOAT_EQ(first.size.x, 374.0f);
    EXPECT_FLOAT_EQ(second.size.x, 0.0f);

    // The right half of the bar is the second tab.
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(290.0f, 665.0f);
    frame();
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
    frame();
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
    frame();
    frame();

    EXPECT_EQ(m_State.tab, 1u);
    EXPECT_FLOAT_EQ(first.size.x, 0.0f);
    EXPECT_FLOAT_EQ(second.size.x, 374.0f);
}

TEST_F(WorkspaceLayoutTest, PreviewDrawsNoTabBarInACompactWindow)
{
    ImGui::GetIO().DisplaySize = ImVec2(390.0f, 700.0f);
    m_State.preview            = true;

    Placement fill;
    ui::layout::WorkspaceLayout workspace;
    workspace.add(std::make_unique<RecordingPanel>(fill), { .region = ui::layout::Region::Fill, .tab = "One" });

    UiContext ctx{ .settings = m_Settings, .run = m_Run, .visuals = m_Visuals, .state = m_State };
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("Test");
    workspace.draw(ctx);
    ImGui::End();
    ImGui::Render();

    EXPECT_GT(fill.size.x, 0.0f);
    for (const ImGuiWindow* window : ImGui::GetCurrentContext()->Windows)
        EXPECT_EQ(std::string_view(window->Name).find("##Tabs"), std::string_view::npos) << window->Name;
}
