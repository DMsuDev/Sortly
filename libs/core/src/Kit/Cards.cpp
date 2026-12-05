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
constexpr int   kGlowRings    = 16;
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

void statCard(std::string_view icon, std::string_view label, std::string_view value,
              std::string_view unit, const ImVec4& color, const ImVec2& size)
{
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImVec2 end(pos.x + size.x, pos.y + size.y);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    const float rounding = scaled(10.0f);
    dl->AddRectFilled(pos, end, palette::getColorU32(palette::Color::SurfaceHi), rounding);
    dl->AddRect(pos, end, palette::getColorU32(palette::Color::CardBorder), rounding);
    // Thin accent strip on the left edge ties the card to its metric color.
    dl->AddRectFilled(ImVec2(pos.x + 1.0f, pos.y + scaled(10.0f)), ImVec2(pos.x + scaled(4.0f), end.y - scaled(10.0f)),
                      toU32(color), scaled(2.0f));

    const float padX = scaled(14.0f);
    const float padY = scaled(9.0f);

    {
        // Caption row: tinted icon followed by the label.
        const ScopedFont font(fonts::Label);
        const ImVec2 iconSize = calcTextSize(icon);
        if (!icon.empty())
            dl->AddText(ImVec2(pos.x + padX, pos.y + padY), toU32(color), icon.data(), icon.data() + icon.size());
        if (!label.empty())
            dl->AddText(ImVec2(pos.x + padX + iconSize.x + scaled(6.0f), pos.y + padY),
                        palette::getColorU32(palette::Color::Muted), label.data(), label.data() + label.size());
    }

    ImVec2 valuePos(pos.x + padX, end.y - padY);
    ImVec2 valueSize(0.0f, 0.0f);
    if (!value.empty())
    {
        const ScopedFont font(fonts::Value);
        valueSize = calcTextSize(value);
        valuePos  = ImVec2(pos.x + padX, end.y - padY - valueSize.y);
        dl->AddText(valuePos, palette::getColorU32(palette::Color::TextBright), value.data(), value.data() + value.size());
    }

    if (!unit.empty())
    {
        const ScopedFont font(fonts::Body);
        const ImVec2 unitSize = calcTextSize(unit);
        dl->AddText(ImVec2(valuePos.x + valueSize.x + scaled(6.0f), end.y - padY - unitSize.y - scaled(2.0f)),
                    palette::getColorU32(palette::Color::TextDim), unit.data(), unit.data() + unit.size());
    }

    ImGui::Dummy(size);
}

void progressBar(float fraction, float height, const ImVec4* color)
{
    const float  width    = ImGui::GetContentRegionAvail().x;
    const ImVec2 pos      = ImGui::GetCursorScreenPos();
    const float  rounding = height * 0.5f;
    fraction = std::clamp(fraction, 0.0f, 1.0f);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + height), palette::getColorU32(palette::Color::Track), rounding);
    if (fraction > 0.0f)
        dl->AddRectFilled(pos, ImVec2(pos.x + std::max(height, width * fraction), pos.y + height),
                          toU32(color ? *color : palette::getColor(palette::Color::Accent)), rounding);

    ImGui::Dummy(ImVec2(width, height));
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
