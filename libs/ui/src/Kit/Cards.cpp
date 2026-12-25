// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Cards.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace Sortly::ui {

namespace {

// Shared by pill() and pillWidth() so they can never disagree.
constexpr float kPillPadX = 12.0f;
constexpr float kPillPadY = 4.0f;

// cornerGlow mesh resolution.
constexpr int   kGlowRings    = 32;
constexpr int   kGlowSegments = 16;
constexpr float kQuarterTurn  = 1.5707964f;

struct GlowLut
{
    std::array<float, kGlowRings + 1>    t{};
    std::array<float, kGlowRings + 1>    fade{};
    std::array<float, kGlowSegments + 1> cosA{};
    std::array<float, kGlowSegments + 1> sinA{};
};

const GlowLut& glowLut()
{
    static const GlowLut lut = [] {
        GlowLut out;
        for (int r = 0; r <= kGlowRings; ++r)
        {
            const float norm = static_cast<float>(r) / static_cast<float>(kGlowRings);
            out.t[static_cast<std::size_t>(r)]    = norm;
            out.fade[static_cast<std::size_t>(r)] = (1.0f - norm) * (1.0f - norm);
        }
        for (int s = 0; s <= kGlowSegments; ++s)
        {
            const float angle = kQuarterTurn * static_cast<float>(s) / static_cast<float>(kGlowSegments);
            out.cosA[static_cast<std::size_t>(s)] = std::cos(angle);
            out.sinA[static_cast<std::size_t>(s)] = std::sin(angle);
        }
        return out;
    }();
    return lut;
}

ImVec2 calcTextSize(std::string_view text) noexcept
{
    if (text.empty())
        return { 0.0f, 0.0f };
    return ImGui::CalcTextSize(text.data(), text.data() + text.size());
}

} // namespace

float pillWidth(std::string_view text)
{
    const ScopedFont font(fonts::Label);
    return calcTextSize(text).x + scaled(kPillPadX) * 2.0f;
}

void pill(std::string_view text, const ImVec4& color)
{
    const float padX = scaled(kPillPadX);
    const float padY = scaled(kPillPadY);

    const ScopedFont font(fonts::Label);
    const ImVec2 textSize = calcTextSize(text);
    const ImVec2 size(textSize.x + padX * 2.0f, textSize.y + padY * 2.0f);
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImVec2 end(pos.x + size.x, pos.y + size.y);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(pos, end, toU32(palette::withAlpha(color, 0.16f)), size.y * 0.5f);
    dl->AddRect(pos, end, toU32(palette::withAlpha(color, 0.45f)), size.y * 0.5f);
    if (!text.empty())
        dl->AddText(ImVec2(pos.x + padX, pos.y + padY), toU32(color), text.data(), text.data() + text.size());

    ImGui::Dummy(size);
}

void cornerGlow(const ImVec2& min, float radius, float rounding, const ImVec4& color, float peakAlpha)
{
    constexpr int stride = kGlowSegments + 1;
    const GlowLut& lut   = glowLut();

    ImDrawList*  dl = ImGui::GetWindowDrawList();
    const ImVec2 uv = ImGui::GetFontTexUvWhitePixel();
    const ImVec2 arc(min.x + rounding, min.y + rounding); // Center of the rounded corner's arc.

    dl->PrimReserve(kGlowRings * kGlowSegments * 6, (kGlowRings + 1) * stride);
    const int first = static_cast<int>(dl->_VtxCurrentIdx);

    for (int ring = 0; ring <= kGlowRings; ++ring)
    {
        const auto  rIdx = static_cast<std::size_t>(ring);
        const float rho  = radius * lut.t[rIdx];
        const ImU32 col  = toU32(palette::withAlpha(color, peakAlpha * lut.fade[rIdx]));

        for (int seg = 0; seg <= kGlowSegments; ++seg)
        {
            const auto sIdx = static_cast<std::size_t>(seg);
            ImVec2 p(min.x + rho * lut.cosA[sIdx], min.y + rho * lut.sinA[sIdx]);

            // Anything outside the rounded corner is projected back onto its arc.
            if (p.x < arc.x && p.y < arc.y)
            {
                const float dx  = p.x - arc.x;
                const float dy  = p.y - arc.y;
                const float len = std::sqrt(dx * dx + dy * dy);
                if (len > rounding)
                    p = ImVec2(arc.x + dx * rounding / len, arc.y + dy * rounding / len);
            }
            dl->PrimWriteVtx(p, uv, col);
        }
    }

    for (int ring = 0; ring < kGlowRings; ++ring)
    {
        for (int seg = 0; seg < kGlowSegments; ++seg)
        {
            const int a = first + ring * stride + seg;
            const int b = a + 1;
            const int c = a + stride + 1;
            const int d = a + stride;
            for (const int index : { a, b, c, a, c, d })
                dl->PrimWriteIdx(static_cast<ImDrawIdx>(index));
        }
    }
}

} // namespace Sortly::ui
