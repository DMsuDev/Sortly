// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "../../libs/ui/src/Panels/ControlsPanel.hpp"
#include "Sortly/System.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>

#include <gtest/gtest.h>

#include <vector>

using namespace Sortly;

namespace {

class ControlsPanelTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ImGui::CreateContext();
        ImGuiIO& io    = ImGui::GetIO();
        io.IniFilename = nullptr;
        unsigned char* pixels = nullptr;
        int width  = 0;
        int height = 0;
        ui::fonts::Body = ui::fonts::Label = io.Fonts->AddFontDefault();
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    }

    void TearDown() override
    {
        System::impl::setGlobalScale(1.0f);
        ui::fonts::Body = ui::fonts::Label = nullptr;
        ImGui::DestroyContext();
    }

    // Every vertex of one frame.
    std::vector<float> frame(ControlsPanel& panel, float height)
    {
        ImGui::GetIO().DisplaySize = ImVec2(800.0f, height);
        UiContext ctx{ .settings = m_Settings, .run = m_Run, .visuals = m_Visuals, .state = m_State,
                       .width = 320.0f, .height = height };
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(800.0f, height));
        ImGui::Begin("Test", nullptr, ImGuiWindowFlags_NoDecoration);
        panel.draw(ctx);
        ImGui::End();
        ImGui::Render();

        std::vector<float> vertices;
        for (const ImDrawList* list : ImGui::GetDrawData()->CmdLists)
            for (const ImDrawVert& vertex : list->VtxBuffer)
            {
                vertices.push_back(vertex.pos.x);
                vertices.push_back(vertex.pos.y);
            }
        return vertices;
    }

    RunSettings   m_Settings;
    RunController m_Run{ nullptr };
    RunVisuals    m_Visuals;
    UiState       m_State;
};

} // namespace

TEST_F(ControlsPanelTest, HoldsStillAtEveryHeightAndScale)
{
    for (const float scale : { 1.0f, 1.25f, 1.5f, 1.75f, 2.0f })
    {
        System::impl::setGlobalScale(scale);
        ControlsPanel panel; // Kept across heights, like a window being resized.
        std::vector<int> moving;
        for (int height = static_cast<int>(450.0f * scale); height < static_cast<int>(1000.0f * scale); ++height)
        {
            const auto size = static_cast<float>(height);
            for (int i = 0; i < 12; ++i)
                frame(panel, size);
            const std::vector<float> settled = frame(panel, size);
            for (int i = 0; i < 4; ++i)
                if (frame(panel, size) != settled)
                {
                    moving.push_back(height);
                    break;
                }
        }
        EXPECT_TRUE(moving.empty()) << "scale " << scale << ": " << moving.size() << " heights flicker, from "
                                    << moving.front() << " to " << moving.back();
    }
}
