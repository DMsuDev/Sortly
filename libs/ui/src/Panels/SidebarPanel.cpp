// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "SidebarPanel.hpp"

#include "Sections/Sections.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Cards.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Kit/Scroll.hpp"
#include "Sortly/Layout/Distribution.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>

namespace Sortly {
namespace {

constexpr float kPadding = 12.0f; // Design pixels.

void drawAlgorithms(UiContext& ctx, float height)
{
    // Neither part has a background of its own: the shade of the column shows through.
    ui::beginScrollArea("##Algorithms", height, ImGuiWindowFlags_NoBackground);
    {
        const ui::ScopedFont font(ui::fonts::Heading);
        ImGui::TextUnformatted("Algorithms");
    }
    UiContext inner = ctx;
    inner.width     = ImGui::GetContentRegionAvail().x;
    sections::algorithms(inner);
    ImGui::EndChild();
}

// The size of the array and the way to a new one, always in view at the foot of the column.
void drawArraySettings(UiContext& ctx, float height)
{
    ImGui::BeginChild("##ArraySettings", ImVec2(0.0f, height), ImGuiChildFlags_None,
                      ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar |
                          ImGuiWindowFlags_NoScrollWithMouse);
    {
        const ui::ScopedFont font(ui::fonts::Label);
        ImGui::TextColored(ui::palette::getColor(ui::palette::Color::Muted), "Array size %d",
                           ctx.settings.elementCount);
    }
    ImGui::SetNextItemWidth(-1.0f);
    drawSizeSlider(ctx.settings, ctx.state);

    ImGui::BeginDisabled(!ctx.settings.complete());
    if (ui::iconButton(ICON_SHUFFLE "  New array", ImVec2(-1.0f, ui::controlHeight(ctx.compact)),
                       ui::ButtonKind::Secondary, ui::fonts::Body))
        ctx.state.post(AppCommand::NewArray);
    ImGui::EndDisabled();
    ImGui::EndChild();
}

[[nodiscard]] float arraySettingsHeight(bool touch)
{
    float label = 0.0f;
    {
        const ui::ScopedFont font(ui::fonts::Label);
        label = ImGui::GetTextLineHeight();
    }
    return label + ImGui::GetFrameHeight() + ui::controlHeight(touch) + ImGui::GetStyle().ItemSpacing.y * 2.0f;
}

} // namespace

void SidebarPanel::draw(UiContext& ctx)
{
    const ui::layout::Distribution& shown = ui::layout::distributionFor(ctx.compact, ctx.state.sidebarOpen);
    ui::beginPanel("##Sidebar", ImVec2(ctx.width, ctx.height), ui::scaled(kPadding, kPadding));

    const float array = shown.sidebarArray ? arraySettingsHeight(ctx.compact) : 0.0f;
    if (shown.sidebarAlgorithms) // A negative height leaves that much room for what follows.
        drawAlgorithms(ctx, shown.sidebarArray ? -(array + ImGui::GetStyle().ItemSpacing.y) : 0.0f);
    if (shown.sidebarArray)
        drawArraySettings(ctx, array);

    ImGui::EndChild();
}

} // namespace Sortly
