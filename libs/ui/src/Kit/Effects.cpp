// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Effects.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"

#include <imgui_internal.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace Sortly::ui {

namespace {

float s_Glow = 1.0f;

// A shadow at the edge of its box is weaker than its color: a blur has spread half of it outside.
constexpr float kShadowEdge = 0.6f;

constexpr int kCornerPoints = 9; // 4 corners of 8 segments: 144 vertices for the 4 loops.
constexpr int kLoopPoints   = 4 * kCornerPoints;
constexpr auto kPerCorner  = static_cast<std::size_t>(kCornerPoints);

struct Loop
{
    float reach; // Fraction of the spread.
    float alpha; // Fraction of the color's alpha.
};
constexpr std::array<Loop, 4> kLoops = { {
    { .reach = 0.0f, .alpha = 1.0f },
    { .reach = 0.3f, .alpha = 0.45f },
    { .reach = 0.6f, .alpha = 0.15f },
    { .reach = 1.0f, .alpha = 0.0f },
}, };

// The way out of each point of a loop. Worked out once: the charts draw dozens of halos a frame.
[[nodiscard]] const std::array<ImVec2, kLoopPoints>& directions()
{
    static const std::array<ImVec2, kLoopPoints> s_directions = [] {
        std::array<ImVec2, kLoopPoints> result{};
        for (std::size_t i = 0uz; i < result.size(); ++i)
        {
            const std::size_t corner = i / kPerCorner;
            const float       turns  = static_cast<float>(corner) + 2.0f +
                                static_cast<float>(i % kPerCorner) / static_cast<float>(kCornerPoints - 1);
            result[i] = ImVec2(std::cos(turns * IM_PI * 0.5f), std::sin(turns * IM_PI * 0.5f));
        }
        return result;
    }();
    return s_directions;
}

// Rings from the edge of the box outwards, fading to nothing. Nothing is drawn inside the box.
void halo(ImDrawList& list, const ImVec2& min, const ImVec2& max, float rounding, float spread, float offsetY,
          const ImVec4& color)
{
    if (spread <= 0.0f || color.w <= 0.0f)
        return;

    constexpr int rings = static_cast<int>(kLoops.size()) - 1;
    const ImVec2  uv    = ImGui::GetFontTexUvWhitePixel();
    rounding            = std::clamp(rounding, 0.0f, std::min(max.x - min.x, max.y - min.y) * 0.5f);

    list.PrimReserve(rings * kLoopPoints * 6, static_cast<int>(kLoops.size()) * kLoopPoints);
    const auto first = static_cast<int>(list._VtxCurrentIdx);

    for (const Loop& loop : kLoops)
    {
        const float grow   = spread * loop.reach;
        const float shift  = offsetY * loop.reach;
        const float radius = rounding + grow;
        const ImU32 col    = ImGui::GetColorU32(palette::withAlpha(color, color.w * loop.alpha));
        // Centers of the corner arcs, in the order they are walked: top left, top right and so on.
        const std::array<ImVec2, 4> centers = { {
            ImVec2(min.x + rounding, min.y + rounding + shift),
            ImVec2(max.x - rounding, min.y + rounding + shift),
            ImVec2(max.x - rounding, max.y - rounding + shift),
            ImVec2(min.x + rounding, max.y - rounding + shift),
        }, };

        const auto& out = directions();
        for (std::size_t i = 0uz; i < out.size(); ++i)
        {
            const ImVec2& center = centers[i / kPerCorner];
            list.PrimWriteVtx(ImVec2(center.x + radius * out[i].x, center.y + radius * out[i].y), uv, col);
        }
    }

    for (int ring = 0; ring < rings; ++ring)
    {
        for (int i = 0; i < kLoopPoints; ++i)
        {
            const int a = first + ring * kLoopPoints + i;
            const int b = first + ring * kLoopPoints + (i + 1) % kLoopPoints;
            const int c = b + kLoopPoints;
            const int d = a + kLoopPoints;
            for (const int index : { a, b, c, a, c, d })
                list.PrimWriteIdx(static_cast<ImDrawIdx>(index));
        }
    }
}

} // namespace

void setGlow(float factor)
{
    s_Glow = factor;
}

float currentGlow()
{
    return s_Glow;
}

void dropShadow(ImDrawList& list, const ImVec2& min, const ImVec2& max, float rounding, float spread, float offsetY)
{
    const ImVec4& shadow = palette::getColor(palette::Color::Shadow);
    halo(list, min, max, rounding, spread, offsetY, palette::withAlpha(shadow, shadow.w * kShadowEdge));
}

void glow(ImDrawList& list, const ImVec2& min, const ImVec2& max, float rounding, float spread, const ImVec4& color,
          float alpha, float offsetY)
{
    // To the sides it spills past the clip: a button at the edge of a scroll area keeps its halo.
    const ImVec2 clipMin = list.GetClipRectMin();
    const ImVec2 clipMax = list.GetClipRectMax();
    list.PushClipRect(ImVec2(clipMin.x - spread, clipMin.y), ImVec2(clipMax.x + spread, clipMax.y), false);
    halo(list, min, max, rounding, spread, offsetY, palette::withAlpha(color, std::min(alpha * s_Glow, 1.0f)));
    list.PopClipRect();
}

void radialLight(ImDrawList& list, const ImVec2& center, const ImVec2& radius, const ImVec4& color, float alpha)
{
    constexpr int kPoints = 48;
    const ImVec2  uv      = ImGui::GetFontTexUvWhitePixel();
    const ImU32   inner   = ImGui::GetColorU32(palette::withAlpha(color, std::min(alpha * s_Glow, 1.0f)));
    const ImU32   outer   = inner & ~IM_COL32_A_MASK;

    list.PrimReserve(kPoints * 3, kPoints + 1);
    const auto first = static_cast<int>(list._VtxCurrentIdx);
    list.PrimWriteVtx(center, uv, inner);
    for (int i = 0; i < kPoints; ++i)
    {
        const float angle = IM_PI * 2.0f * static_cast<float>(i) / static_cast<float>(kPoints);
        list.PrimWriteVtx(ImVec2(center.x + radius.x * std::cos(angle), center.y + radius.y * std::sin(angle)), uv,
                          outer);
    }
    for (int i = 0; i < kPoints; ++i)
        for (const int index : { first, first + 1 + i, first + 1 + (i + 1) % kPoints })
            list.PrimWriteIdx(static_cast<ImDrawIdx>(index));
}

void gradientRect(ImDrawList& list, const ImVec2& min, const ImVec2& max, const ImVec4& from, const ImVec4& to,
                  float rounding, bool vertical)
{
    const int first = list.VtxBuffer.Size;
    list.AddRectFilled(min, max, ImGui::GetColorU32(from), rounding);
    ImGui::ShadeVertsLinearColorGradientKeepAlpha(&list, first, list.VtxBuffer.Size, min,
                                                  vertical ? ImVec2(min.x, max.y) : ImVec2(max.x, min.y),
                                                  ImGui::GetColorU32(from), ImGui::GetColorU32(to));
}

} // namespace Sortly::ui
