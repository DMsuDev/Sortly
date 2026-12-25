// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Cards.hpp"
#include "Sortly/Kit/Effects.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

namespace Sortly::ui {

namespace {

// The shadow of a panel, in design pixels.
constexpr float kShadowSpread = 22.0f;
constexpr float kShadowOffset = 8.0f;

// Shared by pill() and pillWidth() so they can never disagree.
constexpr float kPillPadX = 12.0f;
constexpr float kPillPadY = 4.0f;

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

void beginPanel(const char* id, const ImVec2& size, const ImVec2& padding)
{
    // The surface is drawn here, under the child, so its shadow is not clipped by it.
    ImDrawList&  list     = *ImGui::GetWindowDrawList();
    const ImVec2 min      = ImGui::GetCursorScreenPos();
    const ImVec2 max(min.x + size.x, min.y + size.y);
    const float  rounding = ImGui::GetStyle().ChildRounding;
    dropShadow(list, min, max, rounding, scaled(kShadowSpread), scaled(kShadowOffset));
    gradientRect(list, min, max, palette::getColor(palette::Color::Surface),
                 palette::getColor(palette::Color::SurfaceHi), rounding, true);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, padding);
    {
        const ScopedColor bare(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::BeginChild(id, size, ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    }
    ImGui::PopStyleVar();
}

} // namespace Sortly::ui
