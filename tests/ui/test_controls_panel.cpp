// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "../../libs/ui/src/Panels/ControlsPanel.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>
#include <imgui_internal.h>

#include <gtest/gtest.h>

#include <cstring>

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
        ui::fonts::Body = ui::fonts::Label = nullptr;
        ImGui::DestroyContext();
    }

    void frame(ControlsPanel& panel, float height)
    {
        ImGui::GetIO().DisplaySize = ImVec2(800.0f, height);
        UiContext ctx{ .settings = m_Settings, .run = m_Run, .visuals = m_Visuals, .state = m_State,
                       .width = 320.0f, .height = height, };
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(800.0f, height));
        ImGui::Begin("Test", nullptr, ImGuiWindowFlags_NoDecoration);
        panel.draw(ctx);
        ImGui::End();
        ImGui::Render();
    }

    static constexpr float kTall = 900.0f;

    void frames(ControlsPanel& panel, int count)
    {
        for (int i = 0; i < count; ++i)
            frame(panel, kTall);
    }

    /// Where the mouse rests on a slider of the settings, found by hovering down the column.
    ImVec2 pointOn(ControlsPanel& panel, const char* slider)
    {
        frames(panel, 2);
        const ImGuiContext& g = *ImGui::GetCurrentContext();
        ImGuiID id = 0;
        for (ImGuiWindow* window : g.Windows)
            if (std::strstr(window->Name, "##Settings"))
                id = window->GetID(slider);

        for (int row = 0; row < static_cast<int>(kTall); row += 4)
        {
            const auto y = static_cast<float>(row);
            ImGui::GetIO().AddMousePosEvent(160.0f, y);
            frames(panel, 2);
            if (g.HoveredId == id)
                return { 160.0f, y };
        }
        ADD_FAILURE() << "no slider " << slider;
        return {};
    }

    /// Ctrl+clicks the slider and types a value into it.
    void type(ControlsPanel& panel, const char* slider, const char* value)
    {
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigMacOSXBehaviors = false; // Ctrl stays Ctrl on every platform.
        const ImVec2 at = pointOn(panel, slider);

        io.AddKeyEvent(ImGuiMod_Ctrl, true);
        io.AddMousePosEvent(at.x, at.y);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        frames(panel, 2);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        io.AddKeyEvent(ImGuiMod_Ctrl, false);
        frames(panel, 2);

        io.AddInputCharactersUTF8(value);
        frames(panel, 2);
        io.AddKeyEvent(ImGuiKey_Enter, true);
        frames(panel, 2);
        io.AddKeyEvent(ImGuiKey_Enter, false);
        frames(panel, 2);
    }

    RunSettings   m_Settings;
    RunController m_Run{ nullptr };
    RunVisuals    m_Visuals;
    UiState       m_State;
};

} // namespace

TEST_F(ControlsPanelTest, ATypedArraySizeStaysInRange)
{
    ControlsPanel panel;

    type(panel, "##Elements", "100000");
    EXPECT_EQ(m_Settings.elementCount, RunSettings::kMaxElements);

    type(panel, "##Elements", "0");
    EXPECT_EQ(m_Settings.elementCount, RunSettings::kMinElements);
}
