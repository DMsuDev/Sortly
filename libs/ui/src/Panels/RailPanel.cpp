// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "RailPanel.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Cards.hpp"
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

// Design pixels; fitRail() counts with the same height, gap and padding.
constexpr float kItemHeight = 56.0f;
constexpr float kItemStep   = 62.0f;
constexpr float kPadX       = 6.0f;
constexpr float kPadY       = 8.0f;

// Inside a button, from its top: the icon over its name.
constexpr float kIconBottom  = 40.0f; // The icon is centered between the top and here.
constexpr float kLabelTop    = 30.0f;
constexpr float kLabelBottom = 50.0f;

// One button of the rail at @p at. @p open tints it.
void railButton(UiState& state, const ui::SectionInfo& info, const ImVec2& at, const ImVec2& size, bool open)
{
    ImGui::SetCursorScreenPos(at);
    ImGui::PushID(info.label);
    {
        const ui::ScopedColor flat(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f), !open);
        if (ui::iconButton("##Rail", size, open ? ui::ButtonKind::Tinted : ui::ButtonKind::Secondary))
            state.toggleSection(info.id);
    }
    ImGui::PopID();

    const ImVec2 min = ImGui::GetItemRectMin();
    const float  right = ImGui::GetItemRectMax().x;
    ui::drawCenteredIcon(info.icon, min, ImVec2(right, min.y + ui::scaled(kIconBottom)),
                         palette::getColorU32(open ? palette::Color::Accent : palette::Color::Muted), ui::fonts::Heading);
    ui::drawCenteredIcon(info.label, ImVec2(min.x, min.y + ui::scaled(kLabelTop)),
                         ImVec2(right, min.y + ui::scaled(kLabelBottom)),
                         palette::getColorU32(open ? palette::Color::TextBright : palette::Color::Muted), ui::fonts::Label);
}

} // namespace

void RailPanel::draw(UiContext& ctx)
{
    ui::beginPanel("##Rail", ImVec2(ctx.width, ctx.height), ImVec2(0.0f, 0.0f));

    const ImVec2 origin = ImGui::GetWindowPos();
    const ImVec2 size(ctx.width - ui::scaled(kPadX) * 2.0f, ui::scaled(kItemHeight));
    const float  x    = origin.x + ui::scaled(kPadX);
    const float  step = ui::scaled(kItemStep);
    float        y    = origin.y + ui::scaled(kPadY);

    // The rail offers what changes the charts; the tools wait behind "More", at its foot.
    const auto all   = ui::sections();
    const auto views = static_cast<std::size_t>(std::count_if(all.begin(), all.end(),
                                                              [](const ui::SectionInfo& info) { return !info.tool; }));
    ctx.state.railShown = ui::fitRail(ctx.height / ui::scaled(1.0f), views);

    const float moreY  = origin.y + ctx.height - ui::scaled(kPadY) - size.y;
    bool        onRail = false;

    // A section without a button here opens beside "More"; one that has a button takes the anchor back.
    ctx.state.anchorY = moreY + size.y * 0.5f;
    for (const ui::SectionInfo& info : all.first(ctx.state.railShown))
    {
        const bool open = ctx.state.section == info.id;
        railButton(ctx.state, info, ImVec2(x, y), size, open);
        if (ctx.state.section == info.id)
        {
            ctx.state.anchorY = y + size.y * 0.5f;
            onRail            = true;
        }
        y += step;
    }

    static constexpr ui::SectionInfo kMore{ .id = ui::Section::Menu, .label = "More", .icon = ICON_MENU, .tool = false };
    const ui::Section open = ctx.state.section;
    railButton(ctx.state, kMore, ImVec2(x, moreY), size,
               !onRail && (open == ui::Section::Menu || ui::findSection(open) != nullptr));

    ImGui::EndChild();
}

} // namespace Sortly
