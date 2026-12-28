// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "RailPanel.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Cards.hpp"
#include "Sortly/Kit/Effects.hpp"
#include "Sortly/Kit/Motion.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Layout/Distribution.hpp"
#include "Sortly/Menu/Sections.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace Sortly {
namespace {

namespace palette = ui::palette;

// Design pixels.
constexpr float kPadX          = 6.0f;
constexpr float kSurfaceAlpha  = 0.84f; // As the top bar, so the background lights reach behind it.
constexpr float kTile          = 44.0f; // The square behind an icon.
constexpr float kTileRounding  = 14.0f;
constexpr float kTileTop       = 4.0f;  // From the top of its button.
constexpr float kLabelTop      = 51.0f;
constexpr float kLabelBottom   = 69.0f;
constexpr float kDividerInset  = 14.0f; // From each side of the card.
constexpr float kTileGlow      = 16.0f;

// One button of the rail at @p at: its icon in a tile, over its name. @p open fills the tile.
void railButton(UiState& state, const ui::SectionInfo& info, const ImVec2& at, const ImVec2& size, bool open)
{
    using palette::Color;
    ImGui::SetCursorScreenPos(at);
    ImGui::PushID(info.label);
    if (ImGui::InvisibleButton("##Rail", size))
        state.toggleSection(info.id);
    const float hover = ui::hoverProgress(ImGui::GetItemID(), ImGui::IsItemHovered());
    ImGui::PopID();

    ImDrawList&  list = *ImGui::GetWindowDrawList();
    const float  tile = ui::scaled(kTile);
    const float  rounding = ui::scaled(kTileRounding);
    const ImVec2 min(std::floor(at.x + (size.x - tile) * 0.5f), at.y + ui::scaled(kTileTop));
    const ImVec2 max(min.x + tile, min.y + tile);

    const ImVec4& muted = palette::getColor(Color::Muted);
    ImVec4        icon  = ImLerp(muted, palette::getColor(Color::TextBright), hover);
    ImVec4        name  = icon;
    if (open)
    {
        const ImVec4& accent = palette::getColor(Color::Accent);
        const ImVec4& end    = palette::getColor(Color::AccentEnd);
        ui::glow(list, min, max, rounding, ui::scaled(kTileGlow), ImLerp(accent, end, 0.5f), 0.42f);
        ui::gradientRect(list, min, max, accent, end, rounding, false);
        icon = palette::getColor(Color::OnAccent);
        name = palette::getColor(Color::TextBright);
    }
    else if (hover > 0.0f)
    {
        list.AddRectFilled(min, max, ui::toU32(palette::withAlpha(muted, 0.14f * hover)), rounding);
    }

    ui::drawCenteredIcon(info.icon, min, max, ui::toU32(icon), ui::fonts::Heading);
    ui::drawCenteredIcon(info.shortLabel, ImVec2(at.x, at.y + ui::scaled(kLabelTop)),
                         ImVec2(at.x + size.x, at.y + ui::scaled(kLabelBottom)), ui::toU32(name), ui::fonts::Label);
}

} // namespace

void RailPanel::draw(UiContext& ctx)
{
    // As many sections as the height allows: what changes the charts from the top, the tools at the
    // foot. The rest wait behind "More".
    const auto all      = ui::sections(ui::layout::distributionFor(ctx.compact, ctx.state.sidebarOpen));
    ctx.state.railShown = ui::fitRail(ctx.height / ui::scaled(1.0f), all.size());
    const auto shown    = all.first(ctx.state.railShown);
    const bool more     = shown.size() < all.size();
    const auto tools    = static_cast<std::size_t>(std::ranges::count_if(shown, &ui::SectionInfo::tool));
    const auto atFoot   = tools + (more ? 1 : 0);

    // A strip with the surface of the top bar, not a card.
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    {
        const ui::ScopedColor bare(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::BeginChild("##Rail", ImVec2(ctx.width, ctx.height), ImGuiChildFlags_None,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    }
    ImGui::PopStyleVar(3);

    const ImVec2 origin = ImGui::GetWindowPos();
    ImDrawList&  list   = *ImGui::GetWindowDrawList();
    ui::gradientRect(list, origin, ImVec2(origin.x + ctx.width, origin.y + ctx.height),
                     palette::withAlpha(palette::getColor(palette::Color::Surface), kSurfaceAlpha),
                     palette::getColor(palette::Color::SurfaceHi), 0.0f, true);
    const float edge = origin.x + ctx.width - 1.0f;
    list.AddLine(ImVec2(edge, origin.y), ImVec2(edge, origin.y + ctx.height),
                 palette::getColorU32(palette::Color::Border));

    const ImVec2 size(ctx.width - ui::scaled(kPadX) * 2.0f, ui::scaled(ui::kRailItemHeight));
    const float  x     = origin.x + ui::scaled(kPadX);
    const float  step  = size.y + ui::scaled(ui::kRailItemGap);
    const float  lastY = origin.y + ctx.height - ui::scaled(ui::kRailPadding) - size.y;
    const float  footY = lastY - step * (static_cast<float>(atFoot) - 1.0f);
    float        top   = origin.y + ui::scaled(ui::kRailPadding);
    float        foot  = footY;

    // A section without a button here opens beside "More"; one that has a button takes the anchor back.
    bool onRail       = false;
    ctx.state.anchorY = lastY + size.y * 0.5f;
    for (const ui::SectionInfo& info : shown)
    {
        float&     y    = info.tool ? foot : top;
        const bool open = ctx.state.section == info.id;
        railButton(ctx.state, info, ImVec2(x, y), size, open);
        if (ctx.state.section == info.id)
        {
            ctx.state.anchorY = y + size.y * 0.5f;
            onRail            = true;
        }
        y += step;
    }

    if (atFoot > 0 && shown.size() > tools)
    {
        const float line = std::floor(footY - ui::scaled(ui::kRailDivider) * 0.5f);
        list.AddLine(ImVec2(origin.x + ui::scaled(kDividerInset), line),
                     ImVec2(origin.x + ctx.width - ui::scaled(kDividerInset), line),
                     palette::getColorU32(palette::Color::Border));
    }

    if (more)
    {
        static constexpr ui::SectionInfo kMore{
            .id = ui::Section::Menu, .label = "More", .shortLabel = "More", .icon = ICON_MENU, .tool = false, };
        const ui::Section open = ctx.state.section;
        railButton(ctx.state, kMore, ImVec2(x, lastY), size,
                   !onRail && (open == ui::Section::Menu || ui::findSection(open) != nullptr));
    }

    ImGui::EndChild();
}

} // namespace Sortly
