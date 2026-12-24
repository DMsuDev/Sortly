// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Scroll.hpp"

#include <imgui.h>
#include <imgui_internal.h>

#include <gtest/gtest.h>

namespace {

constexpr float kPanelWidth = 400.0f;
constexpr float kPadding    = 16.0f;

class ScrollAreaTest : public ::testing::Test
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

    /// Draws a padded panel with a 200 px scroll area holding @p contentHeight of content.
    /// The scrollbar appears one frame after the content overflows, so this runs three.
    void draw(float contentHeight)
    {
        for (int i = 0; i < 3; ++i)
        {
            ImGui::NewFrame();
            ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
            ImGui::SetNextWindowSize(ImVec2(kPanelWidth, 300.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(kPadding, kPadding));
            ImGui::Begin("Panel", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar);
            ImGui::PopStyleVar();

            Sortly::ui::beginScrollArea("##Area", 200.0f);

            const ImGuiWindow* area = ImGui::GetCurrentWindow();
            m_ContentWidth = ImGui::GetContentRegionAvail().x;
            m_ContentRight = ImGui::GetCursorScreenPos().x + m_ContentWidth;
            m_HasScrollbar = area->ScrollbarY;
            m_BarLeft      = area->Pos.x + area->Size.x - ImGui::GetStyle().ScrollbarSize;
            m_AreaRight    = area->Pos.x + area->Size.x;

            ImGui::Dummy(ImVec2(10.0f, contentHeight));
            ImGui::EndChild();
            ImGui::End();
            ImGui::Render();
        }
    }

    float m_ContentWidth = 0.0f;
    float m_ContentRight = 0.0f;
    float m_BarLeft      = 0.0f;
    float m_AreaRight    = 0.0f;
    bool  m_HasScrollbar = false;
};

} // namespace

TEST_F(ScrollAreaTest, ContentKeepsItsWidthWhenTheScrollbarAppears)
{
    draw(50.0f);
    EXPECT_FALSE(m_HasScrollbar);
    EXPECT_FLOAT_EQ(m_ContentWidth, kPanelWidth - kPadding * 2.0f);

    draw(1000.0f);
    EXPECT_TRUE(m_HasScrollbar);
    EXPECT_FLOAT_EQ(m_ContentWidth, kPanelWidth - kPadding * 2.0f);
}

TEST_F(ScrollAreaTest, TheScrollbarSitsInTheMarginOfThePanel)
{
    draw(1000.0f);

    EXPECT_GE(m_BarLeft, m_ContentRight);
    EXPECT_LE(m_AreaRight, kPanelWidth);
}
