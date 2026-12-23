// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Buttons.hpp"

#include <imgui.h>

#include <gtest/gtest.h>

using namespace Sortly;

TEST(ToggleSwitchTest, ReportsAClickAnywhereOnItsLabelOrTrack)
{
    ImGui::CreateContext();
    ImGuiIO& io    = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(1280.0f, 720.0f);
    unsigned char* pixels = nullptr;
    int width  = 0;
    int height = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

    bool  pressed = false;
    float drawn   = 0.0f;
    const auto frame = [&] {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::Begin("Test");
        ImGui::SetCursorScreenPos(ImVec2(40.0f, 40.0f));
        pressed = ui::toggleSwitch("##Switch", "Preview", false) || pressed;
        drawn   = ImGui::GetItemRectSize().x;
        ImGui::End();
        ImGui::Render();
    };

    frame(); // Text can only be measured once a frame has set the font.
    for (const float x : { 45.0f, 40.0f + ui::toggleSwitchSize("Preview").x - 5.0f })
    {
        pressed = false;
        io.AddMousePosEvent(x, 45.0f);
        frame();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        frame();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        frame();
        EXPECT_TRUE(pressed) << x;
    }
    EXPECT_FLOAT_EQ(drawn, ui::toggleSwitchSize("Preview").x);

    ImGui::DestroyContext();
}
