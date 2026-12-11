// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "TopBarPanel.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/ThemeManager.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Platform.hpp"
#include "Sortly/Theme/UiTheme.hpp"
#include "Sortly/Kit/UiKit.hpp"
#include <sortrace/algorithms/registry.hpp>

#include <imgui.h>

#include <algorithm>
#include <array>

namespace Sortly {

namespace {

namespace palette = ui::palette;

constexpr float kBarHeight = 60.0f; // Minimum; grows with the font (see barHeight()).
constexpr float kMargin    = 20.0f;
constexpr float kBadge     = 34.0f;

constexpr float kViewPadX = 14.0f; // Frame padding of the segmented buttons.
constexpr float kViewPadY = 5.0f;
constexpr float kViewGap  = 2.0f;
constexpr float kViewPad  = 3.0f;  // Track padding around the segmented buttons.

constexpr float kCtrlWidth  = 34.0f;
constexpr float kCtrlGap    = 2.0f;
constexpr float kCtrlMargin = 10.0f;
constexpr float kDividerGap = 10.0f;

constexpr const char* kEnterFullscreenLabel = "Fullscreen";
constexpr const char* kExitFullscreenLabel  = "Exit fullscreen";

struct ViewOption
{
    const char* label;
    const char* tooltip;
    ViewMode    mode;
};

constexpr std::array<ViewOption, 4> kViewOptions = {{
    { .label = ICON_SINGLE    "  Single",    .tooltip = "One algorithm, full size",    .mode = ViewMode::Single   },
    { .label = ICON_COLUMNS_2 "  Compare 2", .tooltip = "Two algorithms side by side", .mode = ViewMode::Compare2 },
    { .label = ICON_COLUMNS_3 "  Compare 3", .tooltip = "Three algorithms at once",    .mode = ViewMode::Compare3 },
    { .label = ICON_GRID      "  Compare 4", .tooltip = "Four algorithms in a grid",   .mode = ViewMode::Compare4 },
}};

// Tall enough for the controls whatever the font size.
float barHeight() { return std::max(ui::scaled(kBarHeight), ui::compactButtonHeight() + 24_scaled); }

float centeredY(float height) { return (barHeight() - height) * 0.5f; }

void drawLogo()
{
    const float bar    = barHeight();
    const float badge  = ui::scaled(kBadge);
    const float margin = ui::scaled(kMargin);

    const ImVec2 origin = ImGui::GetWindowPos();
    ImDrawList*  dl     = ImGui::GetWindowDrawList();

    // The badge is the theme switch.
    const ImVec2 badgePos(margin, (bar - badge) * 0.5f);
    ImGui::SetCursorPos(badgePos);
    const bool canSwitch = ui::ThemeManager::getThemeCount() > 1;
    ImGui::BeginDisabled(!canSwitch);
    if (ImGui::InvisibleButton("##ThemeSwitch", ImVec2(badge, badge)))
        ui::ThemeManager::requestNext();
    ImGui::EndDisabled();

    const bool hovered = canSwitch && ImGui::IsItemHovered();
    const bool held    = canSwitch && ImGui::IsItemActive();
    if (hovered)
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled | ImGuiHoveredFlags_ForTooltip))
        ui::setTooltip("%s", canSwitch ? "Switch theme" : "Only one theme available");

    const ImVec2 min(origin.x + badgePos.x, origin.y + badgePos.y);
    const ImVec2 max(min.x + badge, min.y + badge);
    const float  rounding = 10_scaled;

    float fill = 0.18f; // Idle
    if (held) fill = 0.40f;
    else if (hovered) fill = 0.30f;

    const float  border   = hovered ? 0.90f : 0.50f;
    dl->AddRectFilled(min, max, ui::toU32(palette::withAlpha(palette::getColor(palette::Color::Accent), fill)), rounding);
    dl->AddRect(min, max, ui::toU32(palette::withAlpha(palette::getColor(palette::Color::Accent), border)), rounding);

    float titleHeight = 0.0f;
    {
        const ui::ScopedFont font(ui::fonts::Title);
        const ImVec2 icon = ImGui::CalcTextSize(ICON_CHART);
        titleHeight = ImGui::GetTextLineHeight();
        dl->AddText(ImVec2(min.x + (badge - icon.x) * 0.5f, min.y + (badge - icon.y) * 0.5f),
                    palette::getColorU32(palette::Color::Accent), ICON_CHART);
    }

    float captionHeight = 0.0f;
    {
        const ui::ScopedFont font(ui::fonts::Label);
        captionHeight = ImGui::GetTextLineHeight();
    }

    const float textX = margin + badge + 10_scaled;
    ImGui::SetCursorPos(ImVec2(textX, centeredY(titleHeight + captionHeight)));
    {
        const ui::ScopedFont font(ui::fonts::Title);
        ImGui::TextUnformatted("Sortly");
    }

    ImGui::SetCursorPosX(textX);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - ImGui::GetStyle().ItemSpacing.y + 1_scaled);
    const ui::ScopedFont font(ui::fonts::Label);
    ImGui::TextDisabled("SORTING LAB  \xC2\xB7  VISUALIZER");
}

// Segmented control: a rounded track with the active view highlighted.
void drawViewSelector(UiContext& ctx)
{
    RunSettings& settings = ctx.settings;

    // Width and height follow the font: a bigger font grows the buttons instead of overflowing them.
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ui::scaled(kViewPadX, kViewPadY));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 9_scaled);

    ImVec2 size(0.0f, ui::compactButtonHeight()); // Equal-width segments: the widest label decides.
    for (const ViewOption& option : kViewOptions)
    {
        const ImVec2 natural = ui::calculateButtonSize(option.label, ui::fonts::Body);
        size.x = std::max(size.x, natural.x);
        size.y = std::max(size.y, natural.y);
    }

    const float gap   = ui::scaled(kViewGap);
    const float pad   = ui::scaled(kViewPad);
    const auto  count = static_cast<float>(kViewOptions.size());
    const float total = size.x * count + gap * (count - 1.0f);

    ImGui::SetCursorPos(ImVec2((ImGui::GetWindowWidth() - total) * 0.5f, centeredY(size.y)));

    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddRectFilled(
        ImVec2(origin.x - pad, origin.y - pad), ImVec2(origin.x + total + pad, origin.y + size.y + pad),
        palette::getColorU32(palette::Color::Track), 12_scaled);

    for (std::size_t i = 0; i < kViewOptions.size(); ++i)
    {
        if (i > 0)
            ImGui::SameLine(0.0f, gap);

        const ViewOption& option    = kViewOptions[i];
        const bool        active    = settings.view == option.mode;
        const bool        available = RunSettings::isViewAvailable(option.mode);

        bool pressed = false;
        {
            const ui::ScopedColor transparent(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f), !active);
            ImGui::BeginDisabled(!available);
            pressed = ui::iconButton(option.label, size,
                                     active ? ui::ButtonKind::Primary : ui::ButtonKind::Secondary,
                                     ui::fonts::Body);
            ImGui::EndDisabled();
        }

        if (pressed && !active)
        {
            settings.setView(option.mode);
            if (settings.complete())
                ctx.run.requestStart(settings);
        }

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled | ImGuiHoveredFlags_ForTooltip))
        {
            if (available)
                ui::setTooltip("%s", option.tooltip);
            else
                ui::setTooltip("Needs %zu algorithms; only %zu are implemented so far.",
                                  slotCount(option.mode), sortrace::algorithms().size());
        }
    }
    ImGui::PopStyleVar(2);
}

// Flat, icon-only button (minimize / maximize / close).
bool windowButton(const char* id, const char* tooltip, const char* icon, float height, bool close = false)
{
    const ui::ScopedColor idle (ImGuiCol_Button,        ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    const ui::ScopedColor hover(ImGuiCol_ButtonHovered, palette::getColor(palette::Color::CloseHover), close);
    const ui::ScopedColor press(ImGuiCol_ButtonActive,  palette::getColor(palette::Color::CloseActive), close);

    const bool pressed = ImGui::Button(id, ImVec2(ui::scaled(kCtrlWidth), height));

    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();
    const ImVec2 center((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);

    const bool hovered = ImGui::IsItemHovered();
    const bool active  = ImGui::IsItemActive();

    // const ImU32 color = ImGui::GetColorU32(ImGuiCol_Text);
    const ImU32 color = close && (hovered || active)
        ? IM_COL32(255, 255, 255, 255)
        : ImGui::GetColorU32(ImGuiCol_Text);

    const ui::ScopedFont font(ui::fonts::Body);
    const ImVec2 textSize = ImGui::CalcTextSize(icon);

    ImGui::GetWindowDrawList()->AddText(
        ImVec2(center.x - textSize.x * 0.5f, center.y - textSize.y * 0.5f),
        color,
        icon);

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
        ui::setTooltip("%s", tooltip);

    return pressed;
}

// [Fullscreen pill] | [minimize] [maximize] [close]
// When the OS draws the frame (Wayland) only the fullscreen pill is shown: the frame has the rest.
void drawWindowControls()
{
    const bool hasFullscreen = Platform::canToggleFullscreen();
    const bool hasFrameCtrls = !Platform::hasNativeFrame();

    if (!hasFullscreen && !hasFrameCtrls)
        return;

    const float height  = ui::compactButtonHeight();
    const float gap     = ui::scaled(kCtrlGap);
    const float divider = ui::scaled(kDividerGap);

    // Sized for the longer label, so the group never shifts when the label changes.
    const float pillWidth     = hasFullscreen ? ui::pillButtonWidth(kExitFullscreenLabel, ICON_MINIMIZE_2) : 0.0f;
    const float controlsWidth = hasFrameCtrls ? ui::scaled(kCtrlWidth) * 3.0f + gap * 2.0f : 0.0f;
    const float sepWidth      = (hasFullscreen && hasFrameCtrls) ? (divider * 2.0f + 1_scaled) : 0.0f;
    const float total         = pillWidth + sepWidth + controlsWidth;

    ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth() - ui::scaled(kCtrlMargin) - total, centeredY(height)));

    if (hasFullscreen)
    {
        const bool fullscreen = Platform::isFullscreen();
        if (ui::pillButton("##Fullscreen", fullscreen ? kExitFullscreenLabel : kEnterFullscreenLabel,
                           fullscreen ? ICON_MINIMIZE_2 : ICON_FULLSCREEN,
                           palette::getColor(palette::Color::Accent), ImVec2(pillWidth, height)))
            Platform::toggleFullscreen();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
            ui::setTooltip("%s (F11)", fullscreen ? "Leave fullscreen" : "Fill the whole screen");
    }

    if (!hasFrameCtrls)
        return;

    if (hasFullscreen)
    {
        ImGui::SameLine(0.0f, divider);
        ui::verticalDivider(height);
        ImGui::SameLine(0.0f, divider);
    }

    if (windowButton("##Minimize", "Minimize", ICON_MINUS, height))
        Platform::minimize();

    ImGui::SameLine(0.0f, gap);
    const bool maximized = Platform::isMaximized();
    if (windowButton("##Maximize", maximized ? "Restore" : "Maximize",
                     maximized ? ICON_RESTORE : ICON_MAXIMIZE, height))
        Platform::toggleMaximize();

    ImGui::SameLine(0.0f, gap);
    if (windowButton("##Close", "Close", ICON_X, height, true))
        Platform::requestClose();
}

} // namespace

void TopBarPanel::draw(UiContext& ctx)
{
    ImGui::BeginChild("TopBar", ImVec2(0.0f, barHeight()), ImGuiChildFlags_None);

    drawLogo();
    drawViewSelector(ctx);
    drawWindowControls();

    // Free space in the bar moves the window; double click maximizes it. With an OS frame, the OS does both.
    if (!Platform::hasNativeFrame() && ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered() &&
        ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            Platform::toggleMaximize();
        else
            Platform::beginWindowDrag();
    }

    ImGui::EndChild();
}

} // namespace Sortly
