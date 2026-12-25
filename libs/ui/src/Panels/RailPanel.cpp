// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "RailPanel.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Overlay.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Menu/Sections.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>

#include <algorithm>
#include <cstddef>

namespace Sortly {
namespace {

namespace palette = ui::palette;

// Design pixels; fitRail() counts with the same step and margin.
constexpr float kIconSide = 40.0f;
constexpr float kIconStep = 48.0f;
constexpr float kMargin   = 8.0f;

// One icon of the rail at @p at. The one whose window is open is filled.
void railButton(UiState& state, const ui::SectionInfo& info, const ImVec2& at, float side)
{
    const bool open = state.section == info.id;

    ImGui::SetCursorScreenPos(at);
    ImGui::PushID(info.label);
    {
        const ui::ScopedColor flat(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f), !open);
        if (ui::iconButton("##Rail", ImVec2(side, side), open ? ui::ButtonKind::Primary : ui::ButtonKind::Secondary))
            state.toggleSection(info.id);
    }
    ImGui::PopID();

    ui::drawCenteredIcon(info.icon, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                         palette::getColorU32(open ? palette::Color::OnAccent : palette::Color::Muted), ui::fonts::Body);
    if (!open && ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) // Open, its window has the name.
        ui::setTooltip("%s", info.label);

    if (state.section == info.id)
        state.anchorY = at.y + side * 0.5f;
}

} // namespace

void RailPanel::draw(UiContext& ctx)
{
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    {
        const ui::ScopedColor surface(ImGuiCol_ChildBg, palette::getColor(palette::Color::Surface));
        ImGui::BeginChild("##Rail", ImVec2(ctx.width, ctx.height), ImGuiChildFlags_None,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    }
    ImGui::PopStyleVar(3);

    const ImVec2 origin = ImGui::GetWindowPos();
    const float  side   = ui::scaled(kIconSide);
    const float  step   = ui::scaled(kIconStep);
    const float  margin = ui::scaled(kMargin);
    const float  x      = origin.x + (ctx.width - side) * 0.5f;

    ImGui::GetWindowDrawList()->AddLine(ImVec2(origin.x + ctx.width - 1.0f, origin.y),
                                        ImVec2(origin.x + ctx.width - 1.0f, origin.y + ctx.height),
                                        palette::getColorU32(palette::Color::Border));

    const auto        all = ui::sections();
    const ui::RailFit fit = ui::fitRail(ctx.height / ui::scaled(1.0f), all.size());
    ctx.state.railShown   = fit.shown;

    // With room for all, what changes the charts goes on top and the tools at the bottom.
    const auto tools = static_cast<std::size_t>(std::count_if(all.begin(), all.end(),
                                                              [](const ui::SectionInfo& info) { return info.tool; }));
    float top    = origin.y + margin;
    float bottom = origin.y + ctx.height - margin - side - (tools > 0 ? static_cast<float>(tools - 1) * step : 0.0f);

    // A section that did not fit opens beside "More"; an icon takes the anchor back when it is the open one.
    const float moreY = origin.y + margin + static_cast<float>(fit.shown) * step;
    if (fit.more)
        ctx.state.anchorY = moreY + side * 0.5f;

    for (std::size_t i = 0; i < fit.shown && i < all.size(); ++i)
    {
        float& y = !fit.more && all[i].tool ? bottom : top;
        railButton(ctx.state, all[i], ImVec2(x, y), side);
        y += step;
    }

    if (fit.more)
    {
        static constexpr ui::SectionInfo kMore{ .id = ui::Section::Menu, .label = "More", .icon = ICON_MENU, .tool = false };
        railButton(ctx.state, kMore, ImVec2(x, moreY), side);
    }

    ImGui::EndChild();
}

} // namespace Sortly
