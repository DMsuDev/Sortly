// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Effects.hpp"
#include "Sortly/Kit/Motion.hpp"

#include <imgui.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <functional>

using namespace Sortly;

namespace {

constexpr ImVec2 kMin(100.0f, 100.0f);
constexpr ImVec2 kMax(300.0f, 200.0f);

class EffectsTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ImGui::CreateContext();
        ImGuiIO& io    = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.DisplaySize = ImVec2(800.0f, 600.0f);
        unsigned char* pixels = nullptr;
        int width  = 0;
        int height = 0;
        io.Fonts->AddFontDefault();
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    }

    void TearDown() override
    {
        ui::setGlow(1.0f);
        ui::setMotion(true);
        ImGui::DestroyContext();
    }

    struct Drawn
    {
        int vertices = 0;
        int alpha    = 0; // The strongest one.
        bool inside  = false; // Some vertex is strictly inside the box.
    };

    static Drawn draw(const std::function<void(ImDrawList&)>& effect)
    {
        ImGui::GetIO().DeltaTime = 1.0f / 60.0f;
        ImGui::NewFrame();
        ImDrawList& list  = *ImGui::GetForegroundDrawList();
        const int   first = list.VtxBuffer.Size;
        effect(list);

        Drawn drawn;
        drawn.vertices = list.VtxBuffer.Size - first;
        for (int i = first; i < list.VtxBuffer.Size; ++i)
        {
            const ImDrawVert& vertex = list.VtxBuffer[i];
            drawn.alpha = std::max(drawn.alpha, static_cast<int>(vertex.col >> IM_COL32_A_SHIFT));
            drawn.inside |= vertex.pos.x > kMin.x + 0.5f && vertex.pos.x < kMax.x - 0.5f &&
                            vertex.pos.y > kMin.y + 0.5f && vertex.pos.y < kMax.y - 0.5f;
        }
        ImGui::Render();
        return drawn;
    }

    static float hover(bool hovered, float delta)
    {
        ImGui::GetIO().DeltaTime = delta;
        ImGui::NewFrame();
        ImGui::Begin("Window");
        const float progress = ui::hoverProgress(ImGui::GetID("item"), hovered);
        ImGui::End();
        ImGui::Render();
        return progress;
    }
};

const ImVec4 kColor(0.2f, 0.6f, 0.9f, 1.0f);

} // namespace

TEST_F(EffectsTest, AShadowStaysWithinItsVertexBudget)
{
    const Drawn shadow = draw([](ImDrawList& list) { ui::dropShadow(list, kMin, kMax, 14.0f, 30.0f, 12.0f); });
    const Drawn halo   = draw([](ImDrawList& list) { ui::glow(list, kMin, kMax, 14.0f, 22.0f, kColor, 0.3f); });

    EXPECT_GT(shadow.vertices, 0);
    EXPECT_LE(shadow.vertices, 200);
    EXPECT_GT(halo.vertices, 0);
    EXPECT_LE(halo.vertices, 200);
}

TEST_F(EffectsTest, AShadowLeavesItsBoxAlone)
{
    EXPECT_FALSE(draw([](ImDrawList& list) { ui::dropShadow(list, kMin, kMax, 0.0f, 30.0f, 12.0f); }).inside);
}

TEST_F(EffectsTest, TheGlowFollowsItsLevel)
{
    const auto strength = [](float factor) {
        ui::setGlow(factor);
        return draw([](ImDrawList& list) { ui::glow(list, kMin, kMax, 8.0f, 20.0f, kColor, 0.6f); }).alpha;
    };
    const int subtle  = strength(0.45f);
    const int medium  = strength(1.0f);
    const int intense = strength(1.9f);

    EXPECT_GT(subtle, 0);
    EXPECT_LT(subtle, medium);
    EXPECT_LT(medium, intense);
    EXPECT_EQ(intense, 255); // 0.6 x 1.9 is more than opaque.
}

TEST_F(EffectsTest, TheBackgroundLightFollowsTheGlowLevel)
{
    const auto strength = [](float factor) {
        ui::setGlow(factor);
        return draw([](ImDrawList& list) { ui::radialLight(list, kMin, ImVec2(400.0f, 300.0f), kColor, 0.12f); }).alpha;
    };
    const int subtle  = strength(0.45f);
    const int intense = strength(1.9f);

    EXPECT_GT(subtle, 0);
    EXPECT_LT(subtle, intense);
}

TEST_F(EffectsTest, ShadowsIgnoreTheGlowLevel)
{
    const auto strength = [](float factor) {
        ui::setGlow(factor);
        return draw([](ImDrawList& list) { ui::dropShadow(list, kMin, kMax, 8.0f, 20.0f, 6.0f); }).alpha;
    };
    EXPECT_EQ(strength(0.45f), strength(1.9f));
}

TEST_F(EffectsTest, HoverTakesAMomentToArrive)
{
    EXPECT_NEAR(hover(true, 0.06f), 0.5f, 0.01f);
    EXPECT_FLOAT_EQ(hover(true, 0.06f), 1.0f);
    EXPECT_NEAR(hover(false, 0.03f), 0.75f, 0.01f);
}

TEST_F(EffectsTest, WithoutMotionHoverIsInstant)
{
    ui::setMotion(false);
    EXPECT_FLOAT_EQ(hover(true, 0.001f), 1.0f);
    EXPECT_FLOAT_EQ(hover(false, 0.001f), 0.0f);
}

TEST_F(EffectsTest, ADisabledButtonDoesNotAnswerThePointer)
{
    ImGui::GetStyle().Colors[ImGuiCol_Button]        = ImVec4(0.0f, 0.0f, 0.0f, 1.0f);
    ImGui::GetStyle().Colors[ImGuiCol_ButtonHovered] = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    ImGui::GetStyle().DisabledAlpha                  = 1.0f;

    // The color under the label, after the pointer has rested on the button.
    const auto face = [](bool disabled) {
        ImGuiIO& io = ImGui::GetIO();
        ImU32    color = 0;
        for (int i = 0; i < 20; ++i)
        {
            io.DeltaTime = 1.0f / 60.0f;
            io.AddMousePosEvent(20.0f, 20.0f);
            ImGui::NewFrame();
            ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
            ImGui::Begin(disabled ? "Off" : "On", nullptr, ImGuiWindowFlags_NoDecoration);
            ImGui::SetCursorScreenPos(ImVec2(0.0f, 0.0f));
            ImGui::BeginDisabled(disabled);
            ui::iconButton("##Button", ImVec2(60.0f, 40.0f), ui::ButtonKind::Secondary, ImGui::GetFont());
            ImGui::EndDisabled();
            const ImDrawList& list = *ImGui::GetWindowDrawList();
            color = 0;
            for (const ImDrawVert& vertex : list.VtxBuffer)
                if (vertex.pos.x == 0.0f && vertex.pos.y > 1.0f && vertex.col >> IM_COL32_A_SHIFT == 255)
                    color = vertex.col;
            ImGui::End();
            ImGui::Render();
        }
        return color;
    };

    ImGui::GetStyle().FrameRounding    = 0.0f;
    ImGui::GetStyle().AntiAliasedFill  = false;
    EXPECT_EQ(face(false), IM_COL32(255, 255, 255, 255));
    EXPECT_EQ(face(true), IM_COL32(0, 0, 0, 255));
}

TEST_F(EffectsTest, AGlowIsNotCutAtTheSidesOfItsWindow)
{
    // A button at the edge of a scroll area keeps its halo whole.
    float windowClip = 0.0f;
    float glowClip   = 0.0f;
    ImGui::GetIO().DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();
    ImGui::Begin("Window");
    ImGui::BeginChild("Area", ImVec2(200.0f, 100.0f));
    ImDrawList& list = *ImGui::GetWindowDrawList();
    windowClip       = list.GetClipRectMin().x;
    const ImVec2 at  = ImGui::GetCursorScreenPos();
    ui::glow(list, at, ImVec2(at.x + 60.0f, at.y + 30.0f), 8.0f, 12.0f, kColor, 0.3f);
    glowClip = list.CmdBuffer.back().ElemCount > 0 ? list.CmdBuffer.back().ClipRect.x
                                                   : list.CmdBuffer[list.CmdBuffer.Size - 2].ClipRect.x;
    ImGui::EndChild();
    ImGui::End();
    ImGui::Render();

    EXPECT_LT(glowClip, windowClip);
}

// ImGui pins a label wider than the padded button to its left padding, off to the right.
TEST_F(EffectsTest, ALabelWiderThanThePaddedButtonStaysCentered)
{
    ImGui::GetStyle().FramePadding = ImVec2(12.0f, 4.0f);
    ImGui::GetIO().DeltaTime       = 1.0f / 60.0f;
    ImGui::NewFrame();
    ImGui::SetNextWindowSize(ImVec2(400.0f, 300.0f)); // Sized, so its first frame draws.
    ImGui::Begin("Window");
    const ImDrawList& list = *ImGui::GetWindowDrawList();
    const int         from = list.VtxBuffer.Size;
    ui::iconButton("WWW##Narrow", ImVec2(29.0f, 29.0f), ui::ButtonKind::Secondary, ImGui::GetFont());

    const ImVec2 white = ImGui::GetIO().Fonts->TexUvWhitePixel;
    float        left  = 10000.0f;
    float        right = 0.0f;
    for (int i = from; i < list.VtxBuffer.Size; ++i)
        if (list.VtxBuffer[i].uv.x != white.x || list.VtxBuffer[i].uv.y != white.y)
        {
            left  = std::min(left, list.VtxBuffer[i].pos.x);
            right = std::max(right, list.VtxBuffer[i].pos.x);
        }
    const float middle = (ImGui::GetItemRectMin().x + ImGui::GetItemRectMax().x) * 0.5f;
    ImGui::End();
    ImGui::Render();

    EXPECT_NEAR((left + right) * 0.5f, middle, 1.0f);
}
