// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "TopBarPanel.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/Effects.hpp"
#include "Sortly/Kit/UiKit.hpp"
#include "Sortly/Layout/Metrics.hpp"
#include "Sortly/Platform.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Shortcuts.hpp"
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

constexpr const char* kTitle = "Sortly";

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

[[nodiscard]] bool squareButton(const char* id, const char* icon, float side)
{
    const bool pressed = ui::iconButton(id, ImVec2(side, side));
    ui::drawCenteredIcon(icon, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                         ImGui::GetColorU32(ImGuiCol_Text), ui::fonts::Body);
    return pressed;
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
    const float  side   = ui::controlHeight(ctx.compact);
    const float  logo   = ui::scaled(kLogoSize);
    // Puts an item of @p height in the middle of the row.
    const auto at = [&](float x, float height) {
        ImGui::SetCursorScreenPos(ImVec2(origin.x + x, origin.y + std::floor((ctx.height - height) * 0.5f)));
    };

    at(margin, logo);
    drawLogo(ImGui::GetCursorScreenPos(), logo);
    const float left = margin + logo + gap;

    // From the right edge inwards.
    float       right     = ctx.width - (Platform::hasNativeFrame() ? margin : frameButtonsWidth() + gap);
    const float menuWidth = ctx.compact ? side + gap : 0.0f;

    // Too narrow for it, F11 still works.
    if (Platform::canToggleFullscreen() &&
        left + ui::viewSelectorWidth(false, side) + gap + menuWidth + side <= right)
    {
        const bool fullscreen = Platform::isFullscreen();
        right -= side;
        at(right, side);
        if (squareButton("##Fullscreen", fullscreen ? ICON_MINIMIZE_2 : ICON_FULLSCREEN, side))
            ctx.state.post(AppCommand::ToggleFullscreen);
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
            ui::setTooltip("%s (%s)", fullscreen ? "Leave fullscreen" : "Fill the whole screen",
                           ui::shortcutLabel(AppCommand::ToggleFullscreen));
        right -= gap;
    }

    if (ctx.compact) // There is no rail, so the sections open from here.
    {
        right -= side;
        at(right, side);
        if (squareButton("##Menu", ICON_MENU, side))
            ctx.state.toggleSection(ui::Section::Menu);
        right -= gap;
    }

    const bool  labelled      = left + ui::viewSelectorWidth(true, side) <= right;
    const float selectorWidth = ui::viewSelectorWidth(labelled, side);
    const float selectorX     = std::max(std::min((ctx.width - selectorWidth) * 0.5f, right - selectorWidth), left);
    at(selectorX, side);
    ui::drawViewSelector(ctx.settings.chart, labelled, side);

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
