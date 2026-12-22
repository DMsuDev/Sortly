// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/WorkspaceLayout.hpp"
#include "Sortly/SessionManager.hpp"

#include <imgui.h>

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
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    }

    void TearDown() override { ImGui::DestroyContext(); }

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
