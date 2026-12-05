// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

namespace Sortly::ui {

namespace {

// pillButton metrics.
constexpr float kGlyphGap  = 8.0f;
constexpr float kGlyphPadX = 14.0f;

// Padding added to one text line to get a compact button height.
constexpr float kCompactPadY = 12.0f;

} // namespace

ImVec2 calculateButtonSize(const char* label, ImFont* font)
{
    const ScopedFont scoped(font ? font : fonts::Heading);
    const ImVec2 padding = ImGui::GetStyle().FramePadding;
    const ImVec2 text    = ImGui::CalcTextSize(label);
    return { text.x + padding.x * 2.0f, text.y + padding.y * 2.0f };
}

float compactButtonHeight()
{
    const ScopedFont font(fonts::Body);
    return ImGui::GetTextLineHeight() + scaled(kCompactPadY);
}

bool iconButton(const char* label, const ImVec2& size, ButtonKind kind, ImFont* font)
{
    const bool primary = kind == ButtonKind::Primary;

    const ScopedColor base   (ImGuiCol_Button,        palette::getColor(palette::Color::ButtonPrimary),       primary);
    const ScopedColor hovered(ImGuiCol_ButtonHovered, palette::getColor(palette::Color::ButtonPrimaryHover),  primary);
    const ScopedColor active (ImGuiCol_ButtonActive,  palette::getColor(palette::Color::ButtonPrimaryActive), primary);
    const ScopedColor text   (ImGuiCol_Text,          palette::getColor(palette::Color::OnAccent),            primary);
    const ScopedFont  scoped (font ? font : fonts::Heading);

    return ImGui::Button(label, size);
}

float pillButtonWidth(const char* label, const char* icon)
{
    const ScopedFont font(fonts::Body);
    return scaled(kGlyphPadX) * 2.0f + ImGui::CalcTextSize(icon).x + scaled(kGlyphGap) + ImGui::CalcTextSize(label).x;
}

bool pillButton(const char* id, const char* label, const char* icon, const ImVec4& tint, const ImVec2& size)
{
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImVec2 end(pos.x + size.x, pos.y + size.y);

    const bool pressed = ImGui::InvisibleButton(id, size);
    const bool hovered = ImGui::IsItemHovered();
    const bool held    = ImGui::IsItemActive();

    float fillAlpha = 0.18f; // idle
    if (held) fillAlpha = 0.40f;
    else if (hovered) fillAlpha = 0.30f;

    const float borderAlpha = hovered ? 0.85f : 0.50f;
    const float rounding    = size.y * 0.5f;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(pos, end, toU32(palette::withAlpha(tint, fillAlpha)), rounding);
    dl->AddRect(pos, end, toU32(palette::withAlpha(tint, borderAlpha)), rounding);

    const ScopedFont font(fonts::Body);

    const ImVec2 iconSize     = ImGui::CalcTextSize(icon);
    const ImVec2 textSize     = ImGui::CalcTextSize(label);
    const float  gap          = scaled(kGlyphGap);
    const float  contentWidth = iconSize.x + gap + textSize.x;

    const float startX  = pos.x + (size.x - contentWidth) * 0.5f;
    const float centerY = pos.y + size.y * 0.5f;

    dl->AddText(ImVec2(startX, centerY - iconSize.y * 0.5f), toU32(tint), icon);
    dl->AddText(ImVec2(startX + iconSize.x + gap, centerY - textSize.y * 0.5f), toU32(tint), label);

    return pressed;
}

void verticalDivider(float height)
{
    const ImVec2 pos   = ImGui::GetCursorScreenPos();
    const float  width = scaled(1.0f);
    const float  inset = height * 0.2f;

    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(pos.x, pos.y + inset), ImVec2(pos.x + width, pos.y + height - inset),
                                              palette::getColorU32(palette::Color::Border));
    ImGui::Dummy(ImVec2(width, height));
}

} // namespace Sortly::ui
