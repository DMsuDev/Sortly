// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Menu.hpp"

#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Shortcuts.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>

#include <format>
#include <string>

namespace Sortly::ui {

namespace {

// Design pixels.
constexpr float kPopupPadX         = 10.0f;
constexpr float kPopupPadY         = 8.0f;
constexpr float kPopupRounding     = 10.0f;
constexpr float kRowGap            = 12.0f; // Added to the text height: the row's height.
constexpr float kColumnGap         = 16.0f; // Between label, shortcut and check mark.
constexpr float kHighlightRounding = 7.0f;

constexpr float kOpenAlpha  = 0.20f;
constexpr float kHoverAlpha = 0.14f;

// Draws an item and paints a rounded highlight under it; ImGui's own is square, so it is hidden.
template <typename Draw>
void withRoundedHighlight(Draw&& draw)
{
    ImDrawList* list = ImGui::GetWindowDrawList();
    list->ChannelsSplit(2);
    list->ChannelsSetCurrent(1);

    const bool open    = draw();
    const bool hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByPopup);

    list->ChannelsSetCurrent(0);
    if (open || hovered)
        list->AddRectFilled(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                            toU32(palette::withAlpha(palette::getColor(palette::Color::Accent),
                                                     open ? kOpenAlpha : kHoverAlpha)),
                            scaled(kHighlightRounding));
    list->ChannelsMerge();
}

void drawItems(const Menu& menu, UiState& state)
{
    const ScopedFont font(fonts::Body);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, scaled(kColumnGap, kRowGap));

    for (const MenuItem& item : menu.items)
    {
        const std::string label = std::format("{}  {}", item.icon, item.label);
        withRoundedHighlight([&] {
            if (ImGui::MenuItem(label.c_str(), shortcutLabel(item.command.id), item.checked))
                state.post(item.command.id, item.command.arg);
            return false;
        });
    }

    ImGui::PopStyleVar();

    // ImGui only does this with keyboard navigation on, and the app leaves it off.
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        ImGui::CloseCurrentPopup();
}

} // namespace

void drawMenus(std::span<const Menu> menus, UiState& state)
{
    const ImVec4 none(0.0f, 0.0f, 0.0f, 0.0f);
    const ScopedColor header(ImGuiCol_Header, none);
    const ScopedColor headerHovered(ImGuiCol_HeaderHovered, none);
    const ScopedColor headerActive(ImGuiCol_HeaderActive, none);
    const ScopedColor border(ImGuiCol_Border, palette::getColor(palette::Color::CardBorder));
    const ScopedColor background(ImGuiCol_PopupBg, palette::getColor(palette::Color::SurfaceHi));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, scaled(kPopupPadX, kPopupPadY));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, scaled(kPopupRounding));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, scaled(1.0f));

    for (const Menu& menu : menus)
        withRoundedHighlight([&] {
            const bool open = ImGui::BeginMenu(menu.label);
            if (open)
            {
                drawItems(menu, state);
                ImGui::EndMenu();
            }
            return open;
        });

    ImGui::PopStyleVar(3);
}

} // namespace Sortly::ui
