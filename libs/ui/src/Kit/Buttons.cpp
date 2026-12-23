// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Overlay.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <algorithm>
#include <format>

namespace Sortly::ui {

namespace {

// pillButton metrics.
constexpr float kGlyphGap  = 8.0f;
constexpr float kGlyphPadX = 14.0f;

// chip metrics, measured from its left edge.
constexpr float kChipDotX      = 18.0f;
constexpr float kChipDotRadius = 9.0f;
constexpr float kChipTextX     = 35.0f;
constexpr float kChipPadRight  = 10.0f;
constexpr float kChipDetailGap = 6.0f;

// toggleSwitch metrics.
constexpr float kSwitchWidth  = 34.0f;
constexpr float kSwitchHeight = 18.0f;
constexpr float kSwitchGap    = 8.0f;
constexpr float kSwitchKnobPad = 3.0f;

// Padding added to one text line to get a compact button height.
constexpr float kCompactPadY = 12.0f;

ImVec2 calcTextSize(std::string_view text) noexcept
{
    if (text.empty())
        return { 0.0f, 0.0f };
    return ImGui::CalcTextSize(text.data(), text.data() + text.size());
}

} // namespace

ImVec2 calculateButtonSize(std::string_view label, ImFont* font)
{
    const ScopedFont scoped(font ? font : fonts::Heading);
    const ImVec2 padding = ImGui::GetStyle().FramePadding;
    const ImVec2 text    = calcTextSize(label);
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

bool chip(const char* label, std::string_view detail, int badge, const ImVec4& accent, const ImVec2& size)
{
    const bool    selected = badge > 0;
    const ImVec4& muted    = palette::getColor(palette::Color::Muted);

    const ScopedColor base   (ImGuiCol_Button,        selected ? palette::withAlpha(accent, 0.16f)
                                                               : palette::getColor(palette::Color::SurfaceHi));
    const ScopedColor hovered(ImGuiCol_ButtonHovered, palette::withAlpha(selected ? accent : muted, selected ? 0.24f : 0.14f));
    const ScopedColor active (ImGuiCol_ButtonActive,  palette::withAlpha(selected ? accent : muted, selected ? 0.32f : 0.22f));
    const ScopedColor border (ImGuiCol_Border,        selected ? palette::withAlpha(accent, 0.8f)
                                                               : palette::getColor(palette::Color::CardBorder));

    // A native button keeps keyboard focus, hover and the disabled state; only its content is custom.
    ImGui::PushID(label);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, scaled(1.0f));
    const bool pressed = ImGui::Button("##Chip", size);
    ImGui::PopStyleVar();
    ImGui::PopID();

    const ImVec2 min  = ImGui::GetItemRectMin();
    const ImVec2 max  = ImGui::GetItemRectMax();
    const float  midY = (min.y + max.y) * 0.5f;

    // ImGui::GetColorU32 applies the current alpha, so a disabled row fades as a whole.
    ImDrawList*  dl = ImGui::GetWindowDrawList();
    const ImVec2 dot(min.x + scaled(kChipDotX), midY);
    float        detailX = max.x - scaled(kChipPadRight);
    {
        const ScopedFont font(fonts::Label);
        if (selected)
        {
            char number[12];
            const auto [out, _] = std::format_to_n(number, sizeof(number) - 1, "{}", badge);
            *out = '\0';

            const ImVec2 numberSize = ImGui::CalcTextSize(number);
            dl->AddCircleFilled(dot, scaled(kChipDotRadius), ImGui::GetColorU32(accent));
            dl->AddText(ImVec2(dot.x - numberSize.x * 0.5f, dot.y - numberSize.y * 0.5f),
                        ImGui::GetColorU32(palette::getColor(palette::Color::OnAccent)), number);
        }
        else
        {
            dl->AddCircle(dot, scaled(kChipDotRadius),
                          ImGui::GetColorU32(palette::getColor(palette::Color::TextDim)), 0, scaled(1.5f));
        }

        const ImVec2 detailSize = calcTextSize(detail);
        detailX -= detailSize.x;
        if (!detail.empty())
            dl->AddText(ImVec2(detailX, midY - detailSize.y * 0.5f),
                        ImGui::GetColorU32(palette::getColor(palette::Color::TextDim)),
                        detail.data(), detail.data() + detail.size());
    }

    dl->PushClipRect(min, ImVec2(detailX - scaled(kChipDetailGap), max.y), true);
    dl->AddText(ImVec2(min.x + scaled(kChipTextX), midY - ImGui::GetTextLineHeight() * 0.5f),
                ImGui::GetColorU32(ImGuiCol_Text), label);
    dl->PopClipRect();

    return pressed;
}

float pillButtonWidth(std::string_view label, std::string_view icon)
{
    const ScopedFont font(fonts::Body);
    return scaled(kGlyphPadX) * 2.0f + calcTextSize(icon).x + scaled(kGlyphGap) + calcTextSize(label).x;
}

bool pillButton(const char* id, std::string_view label, std::string_view icon, const ImVec4& tint, const ImVec2& size)
{
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImVec2 end(pos.x + size.x, pos.y + size.y);

    const bool pressed = ImGui::InvisibleButton(id, size);
    const bool hovered = ImGui::IsItemHovered();
    const bool held    = ImGui::IsItemActive();

    if (hovered)
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    float fillAlpha = 0.18f; // idle
    if (held) fillAlpha = 0.40f;
    else if (hovered) fillAlpha = 0.30f;

    const float borderAlpha = hovered ? 0.85f : 0.50f;
    const float rounding    = size.y * 0.5f;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(pos, end, toU32(palette::withAlpha(tint, fillAlpha)), rounding);
    dl->AddRect(pos, end, toU32(palette::withAlpha(tint, borderAlpha)), rounding);

    const ScopedFont font(fonts::Body);

    const ImVec2 iconSize     = calcTextSize(icon);
    const ImVec2 textSize     = calcTextSize(label);
    const float  gap          = scaled(kGlyphGap);
    const float  contentWidth = iconSize.x + gap + textSize.x;

    const float startX  = pos.x + (size.x - contentWidth) * 0.5f;
    const float centerY = pos.y + size.y * 0.5f;
    const ImU32 tintU32 = toU32(tint);

    if (!icon.empty())
        dl->AddText(ImVec2(startX, centerY - iconSize.y * 0.5f), tintU32, icon.data(), icon.data() + icon.size());
    if (!label.empty())
        dl->AddText(ImVec2(startX + iconSize.x + gap, centerY - textSize.y * 0.5f), tintU32, label.data(), label.data() + label.size());

    return pressed;
}

ImVec2 toggleSwitchSize(std::string_view label)
{
    const ScopedFont font(fonts::Body);
    const ImVec2     text = calcTextSize(label);
    return { text.x + scaled(kSwitchGap + kSwitchWidth),
             std::max(scaled(kSwitchHeight), ImGui::GetTextLineHeight()) };
}

bool toggleSwitch(const char* id, std::string_view label, bool on)
{
    const ImVec2 pos   = ImGui::GetCursorScreenPos();
    const ImVec2 size  = toggleSwitchSize(label);
    const ImVec2 track = scaled(kSwitchWidth, kSwitchHeight);

    const ScopedFont font(fonts::Body);
    const ImVec2     text = calcTextSize(label);

    const bool pressed = ImGui::InvisibleButton(id, size);
    const bool hovered = ImGui::IsItemHovered();
    if (hovered)
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    ImDrawList* dl   = ImGui::GetWindowDrawList();
    const float midY = pos.y + size.y * 0.5f;
    dl->AddText(ImVec2(pos.x, midY - text.y * 0.5f),
                palette::getColorU32(hovered ? palette::Color::TextBright : palette::Color::Muted),
                label.data(), label.data() + label.size());

    const ImVec2 min(pos.x + size.x - track.x, midY - track.y * 0.5f);
    const ImVec2 max(pos.x + size.x, midY + track.y * 0.5f);
    dl->AddRectFilled(min, max, palette::getColorU32(on ? palette::Color::Accent : palette::Color::Track),
                      track.y * 0.5f);
    dl->AddRect(min, max, palette::getColorU32(palette::Color::Border), track.y * 0.5f);

    const float knobX = on ? max.x - track.y * 0.5f : min.x + track.y * 0.5f;
    dl->AddCircleFilled(ImVec2(knobX, midY), track.y * 0.5f - scaled(kSwitchKnobPad),
                        palette::getColorU32(on ? palette::Color::OnAccent : palette::Color::Muted));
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

void drawCenteredIcon(const char* icon, ImVec2 min, ImVec2 max, ImU32 color, ImFont* font)
{
    const ScopedFont scoped(font);
    const ImVec2 size = ImGui::CalcTextSize(icon);
    const ImVec2 position((min.x + max.x - size.x) * 0.5f, (min.y + max.y - size.y) * 0.5f);
    ImGui::GetWindowDrawList()->AddText(position, color, icon);
}

bool windowButton(const char* id, const char* tooltip, const char* icon, const ImVec2& size, bool isClose)
{
    const ScopedColor idle(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    const ScopedColor hover(ImGuiCol_ButtonHovered, palette::getColor(palette::Color::CloseHover), isClose);
    const ScopedColor press(ImGuiCol_ButtonActive, palette::getColor(palette::Color::CloseActive), isClose);

    const bool  pressed     = ImGui::Button(id, size);
    const bool  highlighted = isClose && (ImGui::IsItemHovered() || ImGui::IsItemActive());
    const ImU32 color       = highlighted ? IM_COL32_WHITE : ImGui::GetColorU32(ImGuiCol_Text);

    drawCenteredIcon(icon, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), color, fonts::Body);

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
        setTooltip("%s", tooltip);

    return pressed;
}

} // namespace Sortly::ui
