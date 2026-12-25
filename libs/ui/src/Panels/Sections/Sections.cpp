// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sections.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Overlay.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>

namespace Sortly {

namespace {

// Design pixels.
constexpr float kWidth         = 312.0f;
constexpr float kConsoleWidth  = 460.0f;
constexpr float kPlaybackWidth = 300.0f;
constexpr float kConsoleLines  = 260.0f;

[[nodiscard]] const char* titleOf(ui::Section section)
{
    if (section == ui::Section::Menu)
        return "Menu";
    if (section == ui::Section::Playback)
        return "Speed and size";
    const ui::SectionInfo* info = ui::findSection(section);
    return info != nullptr ? info->label : "";
}

// At the right end of the title: the console can leave the main window.
void drawDetachButton(UiContext& ctx)
{
    const float side = ui::controlHeight(ctx.compact);
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetContentRegionMax().x - side);
    const bool pressed = ui::iconButton("##Detach", ImVec2(side, side));
    ui::drawCenteredIcon(ICON_MAXIMIZE, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                         ImGui::GetColorU32(ImGuiCol_Text), ui::fonts::Body);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
        ui::setTooltip("Open in a window of its own");
    if (pressed)
    {
        ctx.state.console.detached = true;
        ctx.state.closeSection();
    }
}

void drawTitle(ui::Section section, UiContext& ctx)
{
    const ui::ScopedFont font(ui::fonts::Heading);
    // Without the rail, this is the way back to the list of sections.
    if (ctx.compact && ui::findSection(section) != nullptr)
    {
        const float side = ui::controlHeight(true);
        // ImGui puts the text that follows a button on its baseline, so this padding centers the title.
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                            ImVec2(ImGui::GetStyle().FramePadding.x, (side - ImGui::GetTextLineHeight()) * 0.5f));
        const bool back = ui::iconButton("##Back", ImVec2(side, side));
        ImGui::PopStyleVar();
        if (back)
            ctx.state.section = ui::Section::Menu;
        ui::drawCenteredIcon(ICON_CHEVRON_LEFT, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                             ImGui::GetColorU32(ImGuiCol_Text), ui::fonts::Body);
        ImGui::SameLine();
    }
    ImGui::TextUnformatted(titleOf(section));
    if (section == ui::Section::Console && (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) != 0)
        drawDetachButton(ctx);
    ImGui::Spacing();
}

} // namespace

float sectionWidth(ui::Section section)
{
    switch (section)
    {
        case ui::Section::Console:  return kConsoleWidth;
        case ui::Section::Playback: return kPlaybackWidth;
        default:                    return kWidth;
    }
}

void drawSection(ui::Section section, UiContext& ctx)
{
    if (section == ui::Section::None)
        return;

    drawTitle(section, ctx);
    switch (section)
    {
        case ui::Section::Algorithms: sections::algorithms(ctx); break;
        case ui::Section::Results:    sections::results(ctx); break;
        case ui::Section::Appearance: sections::appearance(ctx); break;
        case ui::Section::Console:    drawConsole(ctx.state.console, ui::scaled(kConsoleLines), ctx.compact); break;
        case ui::Section::Shortcuts:  sections::shortcuts(ctx); break;
        case ui::Section::About:      sections::about(ctx); break;
        case ui::Section::Menu:       sections::menu(ctx); break;
        case ui::Section::Playback:
            drawPlaybackSettings(ctx.settings, ctx.state, ImGui::GetContentRegionAvail().x, ctx.compact);
            break;
        case ui::Section::None: break;
    }
}

} // namespace Sortly
