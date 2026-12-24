// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Buttons.hpp"

#include <imgui.h>

#include <gtest/gtest.h>

namespace {

class ChipTest : public ::testing::Test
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

    bool frame()
    {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(ImVec2(400.0f, 200.0f));
        ImGui::Begin("Test");
        const bool pressed = Sortly::ui::chip("Bubble Sort", "O(n log n)", true, ImVec4(0.4f, 0.65f, 1.0f, 1.0f),
                                              ImVec2(200.0f, 38.0f));
        m_Min = ImGui::GetItemRectMin();
        m_Max = ImGui::GetItemRectMax();
        ImGui::End();
        ImGui::Render();
        return pressed;
    }

    ImVec2 m_Min;
    ImVec2 m_Max;
};

} // namespace

TEST_F(ChipTest, FillsTheGivenSizeAndReportsOneClick)
{
    frame();
    EXPECT_FLOAT_EQ(m_Max.x - m_Min.x, 200.0f);
    EXPECT_FLOAT_EQ(m_Max.y - m_Min.y, 38.0f);

    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent((m_Min.x + m_Max.x) * 0.5f, (m_Min.y + m_Max.y) * 0.5f);
    EXPECT_FALSE(frame());
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
    EXPECT_FALSE(frame());
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
    EXPECT_TRUE(frame());
}
