// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Menu.hpp"
#include "Sortly/Kit/Overlay.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/Buttons.hpp"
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

constexpr float kButtonGap         = 4.0f; // Between the menu button and its popup.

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
        if (item.separated)
            ImGui::Separator();
        ImGui::BeginDisabled(item.disabledReason != nullptr);
        withRoundedHighlight([&] {
            if (ImGui::MenuItem(label.c_str(), shortcutLabel(item.command.id), item.checked))
                state.post(item.command.id, item.command.arg);
            return false;
        });
        ImGui::EndDisabled();
        if (item.disabledReason &&
            ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled | ImGuiHoveredFlags_ForTooltip))
            setTooltip("%s", item.disabledReason);
    }

    ImGui::PopStyleVar();

    // ImGui only does this with keyboard navigation on, and the app leaves it off.
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        ImGui::CloseCurrentPopup();
}

/// The popup look, for as long as it lives.
class MenuStyle
{
public:
    MenuStyle()
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, scaled(kPopupPadX, kPopupPadY));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, scaled(kPopupRounding));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, scaled(1.0f));
    }
    ~MenuStyle() { ImGui::PopStyleVar(3); }

    MenuStyle(const MenuStyle&)            = delete;
    MenuStyle& operator=(const MenuStyle&) = delete;

private:
    static constexpr ImVec4 kNone{ 0.0f, 0.0f, 0.0f, 0.0f };

    // ImGui's square highlight is hidden; withRoundedHighlight() draws ours.
    ScopedColor m_Header{ ImGuiCol_Header, kNone };
    ScopedColor m_HeaderHovered{ ImGuiCol_HeaderHovered, kNone };
    ScopedColor m_HeaderActive{ ImGuiCol_HeaderActive, kNone };
    ScopedColor m_Border{ ImGuiCol_Border, palette::getColor(palette::Color::CardBorder) };
    ScopedColor m_Background{ ImGuiCol_PopupBg, palette::getColor(palette::Color::SurfaceHi) };
};

} // namespace

void drawMenus(std::span<const Menu> menus, UiState& state)
{
    const MenuStyle style;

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
}

void drawMenuButton(std::span<const Menu> menus, UiState& state, const ImVec2& size)
{
    constexpr const char* kPopup = "##AppMenu";
    const MenuStyle style;

    withRoundedHighlight([&] {
        const ImVec4 none(0.0f, 0.0f, 0.0f, 0.0f);
        const ScopedColor idle(ImGuiCol_Button, none);
        const ScopedColor hovered(ImGuiCol_ButtonHovered, none);
        const ScopedColor active(ImGuiCol_ButtonActive, none);
        if (ImGui::Button("##MenuButton", size))
            ImGui::OpenPopup(kPopup);
        // Drawn by hand: a theme's frame padding can exceed the button and push a label off center.
        drawCenteredIcon(ICON_MENU, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                         ImGui::GetColorU32(ImGuiCol_Text), ImGui::GetFont());
        return ImGui::IsPopupOpen(kPopup);
    });

    // Under the button and aligned to its right edge, so it stays inside a narrow window.
    ImGui::SetNextWindowPos(ImVec2(ImGui::GetItemRectMax().x, ImGui::GetItemRectMax().y + scaled(kButtonGap)),
                            ImGuiCond_Always, ImVec2(1.0f, 0.0f));
    if (!ImGui::BeginPopup(kPopup))
        return;

    for (const Menu& menu : menus)
    {
        {
            const ScopedFont font(fonts::Label);
            ImGui::TextDisabled("%s", menu.label);
        }
        drawItems(menu, state);
    }
    ImGui::EndPopup();
}

} // namespace Sortly::ui
