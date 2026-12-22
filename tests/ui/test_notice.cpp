// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Overlay.hpp"

#include <imgui.h>
#include <imgui_internal.h>

#include <gtest/gtest.h>

using namespace Sortly;

namespace {

class NoticeTest : public ::testing::Test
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

    // Draws one frame that lasts @p seconds and reports whether the notice was on it.
    bool frame(float& secondsLeft, float seconds)
    {
        ImGui::GetIO().DeltaTime = seconds;
        ImGui::NewFrame();
        ui::drawNotice("Saved.", secondsLeft);
        ImGui::Render();
        const ImGuiWindow* window = ImGui::FindWindowByName("##Notice");
        return window && window->Active;
    }
};

} // namespace

TEST_F(NoticeTest, ShowsUntilItsTimeRunsOut)
{
    float secondsLeft = 1.0f;

    EXPECT_TRUE(frame(secondsLeft, 0.4f));
    EXPECT_TRUE(frame(secondsLeft, 0.4f));
    EXPECT_TRUE(frame(secondsLeft, 0.4f)); // Its last frame.
    EXPECT_FALSE(frame(secondsLeft, 0.4f));
}

TEST_F(NoticeTest, DoesNotTakeTheMouse)
{
    float secondsLeft = 1.0f;
    frame(secondsLeft, 0.1f);

    const ImGuiWindow* window = ImGui::FindWindowByName("##Notice");
    ASSERT_NE(window, nullptr);
    EXPECT_TRUE(window->Flags & ImGuiWindowFlags_NoInputs);
}
