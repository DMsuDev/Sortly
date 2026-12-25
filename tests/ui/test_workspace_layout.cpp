// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/WorkspaceLayout.hpp"
#include "Sortly/SessionManager.hpp"

#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>
#include <imgui_internal.h>

#include <gtest/gtest.h>

#include <memory>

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

    RecordingPanel(Placement& placement, float wanted) : m_Placement(placement), m_Wanted(wanted) {}

    void draw(UiContext& ctx) override
    {
        m_Placement = { .position = ImGui::GetCursorScreenPos(), .size = ImVec2(ctx.width, ctx.height) };
        ImGui::Dummy(m_Placement.size);
    }

    [[nodiscard]] float preferredHeight(float /*width*/, bool /*compact*/) const override { return m_Wanted; }

private:
    Placement& m_Placement;
    float      m_Wanted = 0.0f;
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

    void frame(ui::layout::WorkspaceLayout& workspace)
    {
        UiContext ctx{ .settings = m_Settings, .run = m_Run, .visuals = m_Visuals, .state = m_State };
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
        ImGui::Begin("Test");
        workspace.draw(ctx);
        ImGui::End();
        ImGui::Render();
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
    Placement rail;
    Placement fill;
    ui::layout::WorkspaceLayout workspace;
    workspace.add(std::make_unique<RecordingPanel>(rail), { .region = ui::layout::Region::Rail, .size = 86.0f });
    workspace.add(std::make_unique<RecordingPanel>(fill), { .region = ui::layout::Region::Fill });

    frame(workspace);

    EXPECT_FLOAT_EQ(rail.position.x, 12.0f);
    EXPECT_FLOAT_EQ(rail.size.x, 86.0f);
    EXPECT_FLOAT_EQ(rail.size.y, 696.0f);
    EXPECT_FLOAT_EQ(fill.position.x, 110.0f);
    EXPECT_FLOAT_EQ(fill.size.x, 1158.0f);
    EXPECT_FLOAT_EQ(workspace.rect(ui::layout::Region::Fill).x, 110.0f);
}

TEST_F(WorkspaceLayoutTest, TheBottomPanelGetsTheHeightItAsksFor)
{
    Placement fill;
    Placement bottom;
    ui::layout::WorkspaceLayout workspace;
    workspace.add(std::make_unique<RecordingPanel>(fill), { .region = ui::layout::Region::Fill });
    workspace.add(std::make_unique<RecordingPanel>(bottom, 100.0f), { .region = ui::layout::Region::Bottom, .size = 52.0f });

    frame(workspace);

    EXPECT_FLOAT_EQ(bottom.size.y, 100.0f);
    EXPECT_FLOAT_EQ(bottom.position.y, 608.0f);
    EXPECT_FLOAT_EQ(fill.size.y, 582.0f);
}
