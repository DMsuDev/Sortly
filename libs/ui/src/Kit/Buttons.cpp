// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Effects.hpp"
#include "Sortly/Kit/Motion.hpp"
#include "Sortly/Kit/Overlay.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui_internal.h>

#include <algorithm>

namespace Sortly::ui {

namespace {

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
// The smallest target a finger hits reliably.
constexpr float kTouchHeight = 44.0f;

ImVec2 calcTextSize(std::string_view text) noexcept
{
    if (text.empty())
        return { 0.0f, 0.0f };
    return ImGui::CalcTextSize(text.data(), text.data() + text.size());
}

// What makes a button stand out, under its label.
void drawButtonFace(ImDrawList& dl, const ImVec2& min, const ImVec2& max, ButtonKind kind, float hover, bool held)
{
    using palette::Color;
    const float   rounding = ImGui::GetStyle().FrameRounding;
    const ImVec4& accent   = palette::getColor(Color::Accent);
    const ImVec4& end      = palette::getColor(Color::AccentEnd);
    const ImVec4  halo     = ImLerp(accent, end, 0.5f);

    if (kind == ButtonKind::Primary)
    {
        const ImVec4 from = held ? palette::getColor(Color::ButtonPrimaryActive)
                                 : ImLerp(palette::getColor(Color::ButtonPrimary),
                                          palette::getColor(Color::ButtonPrimaryHover), hover);
        const ImVec4 to   = ImLerp(end, ImVec4(1.0f, 1.0f, 1.0f, end.w), held ? 0.0f : 0.12f * hover);

        dropShadow(dl, min, max, rounding, scaled(8.0f), scaled(3.0f));
        glow(dl, min, max, rounding, scaled(16.0f), halo, 0.36f, scaled(4.0f));
        gradientRect(dl, min, max, from, to, rounding, false);
    }
    else
    {
        const ImVec4 fill = ImLerp(ImGui::GetStyleColorVec4(ImGuiCol_FrameBg), accent, 0.2f + 0.08f * hover);
        glow(dl, min, max, rounding, scaled(12.0f), halo, 0.28f, scaled(2.0f));
        dl.AddRectFilled(min, max, ImGui::GetColorU32(fill), rounding);
        dl.AddRect(min, max, ImGui::GetColorU32(palette::withAlpha(accent, 0.48f)), rounding, ImDrawFlags_None,
                   scaled(1.0f));
    }
}

} // namespace

float compactButtonHeight()
{
    const ScopedFont font(fonts::Body);
    return ImGui::GetTextLineHeight() + scaled(kCompactPadY);
}

float controlHeight(bool touch)
{
    return touch ? std::max(scaled(kTouchHeight), compactButtonHeight()) : compactButtonHeight();
}

bool iconButton(const char* label, const ImVec2& size, ButtonKind kind, ImFont* font)
{
    const bool    filled = kind != ButtonKind::Secondary; // Its face is drawn here, not by ImGui.
    const ImGuiID id     = ImGui::GetID(label);
    // ImGui remembers a disabled item as hovered too.
    const bool    off    = (GImGui->CurrentItemFlags & ImGuiItemFlags_Disabled) != 0;
    const float   hover  = hoverProgress(id, !off && GImGui->HoveredIdPreviousFrame == id);
    const bool    held   = GImGui->ActiveId == id;

    // Read before anything is pushed: the caller may have made the button flat.
    const ImVec4 rest   = ImGui::GetStyleColorVec4(ImGuiCol_Button);
    const ImVec4 shade  = ImLerp(rest, ImGui::GetStyleColorVec4(ImGuiCol_ButtonHovered), hover);
    const bool   raised = !filled && rest.w > 0.0f;
    const ImVec4 clear(0.0f, 0.0f, 0.0f, 0.0f);

    const ScopedColor base   (ImGuiCol_Button,        filled ? clear : shade);
    const ScopedColor hovered(ImGuiCol_ButtonHovered, filled ? clear : shade);
    const ScopedColor active (ImGuiCol_ButtonActive,  clear, filled);
    const ScopedColor text   (ImGuiCol_Text,
                              palette::getColor(kind == ButtonKind::Primary ? palette::Color::OnAccent
                                                                            : palette::Color::Accent),
                              filled);
    const ScopedFont  scoped (font ? font : fonts::Heading);

    ImDrawList*        dl = ImGui::GetWindowDrawList();
    ImDrawListSplitter layers; // The face goes under the label, but needs the button's rectangle.
    layers.Split(dl, 2);
    layers.SetCurrentChannel(dl, 1);
    // A button of a given width needs no side padding, which would push a wide label off center.
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(size.x != 0.0f ? 0.0f : ImGui::GetStyle().FramePadding.x, ImGui::GetStyle().FramePadding.y));
    const bool   pressed = ImGui::Button(label, size);
    ImGui::PopStyleVar();
    const ImVec2 min     = ImGui::GetItemRectMin();
    const ImVec2 max     = ImGui::GetItemRectMax();

    layers.SetCurrentChannel(dl, 0);
    if (filled)
        drawButtonFace(*dl, min, max, kind, hover, held);
    else if (raised)
        dropShadow(*dl, min, max, ImGui::GetStyle().FrameRounding, scaled(3.0f), scaled(1.0f));
    layers.Merge(dl);

    return pressed;
}

bool chip(const char* label, std::string_view detail, bool selected, const ImVec4& accent, const ImVec2& size)
{
    const ImVec4& muted = palette::getColor(palette::Color::Muted);

    const ScopedColor base   (ImGuiCol_Button,        selected ? palette::withAlpha(accent, 0.16f)
                                                               : palette::getColor(palette::Color::SurfaceHi));
    const ScopedColor hovered(ImGuiCol_ButtonHovered, palette::withAlpha(selected ? accent : muted, selected ? 0.24f : 0.14f));
    const ScopedColor active (ImGuiCol_ButtonActive,  palette::withAlpha(selected ? accent : muted, selected ? 0.32f : 0.22f));
    const ScopedColor border (ImGuiCol_Border,        selected ? palette::withAlpha(accent, 0.8f)
                                                               : palette::getColor(palette::Color::CardBorder));

    // A native button keeps keyboard focus, hover and the disabled state; only its content is custom.
    ImGui::PushID(label);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, scaled(1.0f));
    ImDrawList*        list = ImGui::GetWindowDrawList();
    ImDrawListSplitter layers;
    layers.Split(list, 2);
    layers.SetCurrentChannel(list, 1);
    const bool pressed = ImGui::Button("##Chip", size);
    layers.SetCurrentChannel(list, 0);
    if (selected)
        glow(*list, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), ImGui::GetStyle().FrameRounding, scaled(12.0f),
             accent, 0.22f, scaled(2.0f));
    layers.Merge(list);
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
            dl->AddCircleFilled(dot, scaled(kChipDotRadius), ImGui::GetColorU32(accent));
        else
            dl->AddCircle(dot, scaled(kChipDotRadius),
                          ImGui::GetColorU32(palette::getColor(palette::Color::TextDim)), 0, scaled(1.5f));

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

ImVec2 toggleSwitchSize(std::string_view label)
{
    const ScopedFont font(fonts::Body);
    const ImVec2     text = calcTextSize(label);
    return { text.x + scaled(kSwitchGap + kSwitchWidth),
             std::max(scaled(kSwitchHeight), ImGui::GetTextLineHeight()) };
}

bool toggleSwitch(const char* id, std::string_view label, bool on, const ImVec2& minSize)
{
    const ImVec2 pos   = ImGui::GetCursorScreenPos();
    const ImVec2 least = toggleSwitchSize(label);
    const ImVec2 size(std::max(least.x, minSize.x), std::max(least.y, minSize.y));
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
