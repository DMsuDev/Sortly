// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "TopBarPanel.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/Effects.hpp"
#include "Sortly/Kit/UiKit.hpp"
#include "Sortly/Layout/Metrics.hpp"
#include "Sortly/Layout/TopBarLayout.hpp"
#include "Sortly/Model/Cycle.hpp"
#include "Sortly/Platform.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Shortcuts.hpp"
#include "Sortly/Theme/ThemeManager.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTextures.hpp"
#include "Sortly/Theme/UiTheme.hpp"
#include "Sortly/Widgets/ChartControls.hpp"

#include <imgui.h>

#include <algorithm>
#include <cmath>

namespace Sortly {
namespace {

namespace palette = ui::palette;

// Design pixels.
constexpr float kEdgeMargin = 12.0f; // Between the window edge and what the bar draws.
constexpr float kGap        = 8.0f;
constexpr float kLogoSize   = 34.0f;
// Of the selector with its frame and of the buttons, at every window size: the 44 px of a touch
// layout would leave the bar no air.
constexpr float kControlHeight = 38.0f;

constexpr float kNamePadX = 14.0f; // Before and after what a named button says.

constexpr const char* kTitle           = "Sortly";
constexpr const char* kEnterFullscreen = ICON_FULLSCREEN "  Fullscreen";
constexpr const char* kExitFullscreen  = ICON_MINIMIZE_2 "  Exit fullscreen";

[[nodiscard]] float frameButtonsWidth()
{
    return Platform::hasNativeFrame() ? 0.0f : ui::scaled(ui::layout::kWindowButtonWidth) * 3.0f;
}

void drawLogo(const ImVec2& min, float size)
{
    const ImVec2 max(min.x + size, min.y + size);
    if (ui::textures::Logo.valid())
        ImGui::GetWindowDrawList()->AddImage(ui::textures::Logo.id(), min, max);
    else
        ui::drawCenteredIcon(ICON_CHART, min, max, palette::getColorU32(palette::Color::Accent), ui::fonts::Title);
}

// The logo is also the quick way to the next theme.
void drawLogoButton(UiState& state, float size)
{
    const ImVec2 min = ImGui::GetCursorScreenPos();
    if (ImGui::InvisibleButton("##Logo", ImVec2(size, size)))
        state.post(AppCommand::ApplyTheme, nextInCycle(ui::ThemeManager::getThemeNames(),
                                                       ui::ThemeManager::getCurrentThemeName()));
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
        ui::setTooltip("Next theme: %s", nextInCycle(ui::ThemeManager::getThemeNames(),
                                                     ui::ThemeManager::getCurrentThemeName()).c_str());
    drawLogo(min, size);
}

// A button of the bar: an icon alone, or an icon and its name.
[[nodiscard]] bool barButton(const char* id, const char* text, const ImVec2& size)
{
    const bool pressed = ui::iconButton(id, size);
    ui::drawCenteredIcon(text, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                         ImGui::GetColorU32(ImGuiCol_Text), ui::fonts::Body);
    return pressed;
}

[[nodiscard]] float namedWidth(const char* text)
{
    const ui::ScopedFont font(ui::fonts::Body);
    return ImGui::CalcTextSize(text).x + ui::scaled(kNamePadX) * 2.0f;
}

void drawColumnButton(UiState& state, const ImVec2& size)
{
    const auto kind = state.sidebarOpen ? ui::ButtonKind::Tinted : ui::ButtonKind::Secondary;
    if (ui::iconButton("##Column", size, kind))
        state.post(AppCommand::TogglePanel); // Applied before the next layout, like the key.
    ui::drawCenteredIcon(ICON_LIST, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                         ImGui::GetColorU32(ImGuiCol_Text), ui::fonts::Body);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
        ui::setTooltip("Show or hide the side column (%s)", ui::shortcutLabel(AppCommand::TogglePanel));
}

void drawFullscreenButton(UiState& state, const char* text, const ImVec2& size)
{
    if (barButton("##Fullscreen", text, size))
        state.post(AppCommand::ToggleFullscreen);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
        ui::setTooltip("%s (%s)", Platform::isFullscreen() ? "Leave fullscreen" : "Fill the whole screen",
                       ui::shortcutLabel(AppCommand::ToggleFullscreen));
}

[[nodiscard]] bool frameButton(const char* id, const char* tooltip, const char* icon,
                               float height, bool isClose = false)
{
    const ImVec2 size(ui::scaled(ui::layout::kWindowButtonWidth), height);
    const bool   pressed = ui::windowButton(id, tooltip, icon, size, isClose);
    return pressed && !Platform::isOnResizeEdge(); // A resize from the corner must not close.
}

// Minimize, maximize and close, flush with the top right corner.
void drawFrameButtons(UiState& state, float height)
{
    const ImVec2 origin = ImGui::GetWindowPos();
    ImGui::SetCursorScreenPos(ImVec2(origin.x + ImGui::GetWindowWidth() - frameButtonsWidth(), origin.y));

    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);

    if (frameButton("##Minimize", "Minimize", ICON_MINUS, height))
        state.post(AppCommand::Minimize);

    ImGui::SameLine(0.0f, 0.0f);
    const bool maximized = Platform::isMaximized();
    if (frameButton("##Maximize", maximized ? "Restore" : "Maximize",
                    maximized ? ICON_RESTORE : ICON_MAXIMIZE, height))
        state.post(AppCommand::ToggleMaximize);

    ImGui::SameLine(0.0f, 0.0f);
    if (frameButton("##Close", "Close", ICON_X, height, true))
        state.post(AppCommand::Exit);

    ImGui::PopStyleVar();
}

// Free space in the bar moves the window; double click maximizes it.
// With an OS frame, the OS handles both.
void handleWindowDrag(UiState& state)
{
    if (Platform::hasNativeFrame() || !ImGui::IsWindowHovered() || ImGui::IsAnyItemHovered() ||
        !ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        return;

    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
        state.post(AppCommand::ToggleMaximize);
    else
        Platform::beginWindowDrag();
}

} // namespace

// One row. The view selector sits in the middle; the rest gives way to it as the window narrows.
void TopBarPanel::draw(UiContext& ctx)
{
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    {
        const ui::ScopedColor bare(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::BeginChild("##TopBar", ImVec2(ctx.width, ctx.height), ImGuiChildFlags_None,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    }
    ImGui::PopStyleVar(3);

    const ImVec2 origin = ImGui::GetWindowPos();
    // Slightly see-through, so the background lights reach behind it.
    ui::gradientRect(*ImGui::GetWindowDrawList(), origin, ImVec2(origin.x + ctx.width, origin.y + ctx.height),
                     palette::withAlpha(palette::getColor(palette::Color::Surface), 0.84f),
                     palette::getColor(palette::Color::SurfaceHi), 0.0f, true);
    const float  margin = ui::scaled(kEdgeMargin);
    const float  gap    = ui::scaled(kGap);
    const float  side   = std::max(ui::scaled(kControlHeight), ui::compactButtonHeight());
    const float  track  = ui::scaled(ui::kViewTrackPadding);
    const float  view   = side - track * 2.0f; // The selector inside its frame.
    const float  logo   = ui::scaled(kLogoSize);
    // Puts an item of @p height in the middle of the row.
    const auto at = [&](float x, float height) {
        ImGui::SetCursorScreenPos(ImVec2(origin.x + x, origin.y + std::floor((ctx.height - height) * 0.5f)));
    };

    at(margin, logo);
    drawLogoButton(ctx.state, logo);
    const float left = margin + logo + gap;

    // From the right edge inwards.
    float right = ctx.width - (Platform::hasNativeFrame() ? margin : frameButtonsWidth() + gap);
    if (ctx.compact) // There is no rail, so the sections open from here.
    {
        right -= side;
        at(right, side);
        if (barButton("##Menu", ICON_MENU, ImVec2(side, side)))
            ctx.state.toggleSection(ui::Section::Menu);
        right -= gap;
    }

    if (!ctx.compact) // A compact window has no column to show.
    {
        right -= side;
        at(right, side);
        drawColumnButton(ctx.state, ImVec2(side, side));
        right -= gap;
    }

    const bool fullscreen = Platform::isFullscreen();

    ui::layout::TopBarWidths widths{ .viewNames = ui::viewSelectorWidth(true, view) + track * 2.0f,
                                     .viewIcons = ui::viewSelectorWidth(false, view) + track * 2.0f, };
    if (Platform::canToggleFullscreen()) // Where it does not fit either, F11 still works.
    {
        widths.fullscreenIcon = side;
        // Room for the longer name, so nothing moves when it changes.
        widths.fullscreenName = namedWidth(kExitFullscreen);
    }
    const ui::layout::TopBarFit fit = ui::layout::fitTopBar(right - left, widths, gap);

    if (fit.fullscreen != ui::layout::FullscreenButton::Hidden)
    {
        const bool  named = fit.fullscreen == ui::layout::FullscreenButton::Named;
        const float width = named ? widths.fullscreenName : widths.fullscreenIcon;
        const char* text  = fullscreen ? ICON_MINIMIZE_2 : ICON_FULLSCREEN;
        if (named)
            text = fullscreen ? kExitFullscreen : kEnterFullscreen;
        right -= width;
        at(right, side);
        drawFullscreenButton(ctx.state, text, ImVec2(width, side));
        right -= gap;
    }

    const float selectorWidth = fit.viewNames ? widths.viewNames : widths.viewIcons;
    const float selectorX     = std::max(std::min((ctx.width - selectorWidth) * 0.5f, right - selectorWidth), left);
    at(selectorX + track, view);
    ui::drawViewSelector(ctx.settings.chart, fit.viewNames, view);

    {
        const ui::ScopedFont font(ui::fonts::Title);
        if (left + ImGui::CalcTextSize(kTitle).x + gap <= selectorX)
        {
            at(left, ImGui::GetTextLineHeight());
            ImGui::TextUnformatted(kTitle);
        }
    }

    if (!Platform::hasNativeFrame())
        drawFrameButtons(ctx.state, ctx.height);

    handleWindowDrag(ctx.state);
    const float bottom = origin.y + ctx.height - 1.0f;
    ImGui::GetWindowDrawList()->AddLine(ImVec2(origin.x, bottom), ImVec2(origin.x + ctx.width, bottom),
                                        palette::getColorU32(palette::Color::Border));
    ImGui::EndChild();
}

} // namespace Sortly
