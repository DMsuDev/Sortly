// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sections.hpp"

#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Layout/Distribution.hpp"
#include "Sortly/Scaling.hpp"

#include <imgui.h>

#include <algorithm>

namespace Sortly::sections {

namespace {

// Design pixels.
constexpr float kRowHeight = 36.0f;
constexpr float kIconX     = 10.0f;
constexpr float kTextX     = 38.0f;

} // namespace

void menu(UiContext& ctx)
{
    const auto all = ui::sections(ui::layout::distributionFor(ctx.compact, ctx.state.sidebarOpen));
    // The rail already offers the first ones; a compact window has no rail.
    const std::size_t first  = ctx.compact ? 0 : std::min(ctx.state.railShown, all.size());
    const float       height = std::max(ui::scaled(kRowHeight), ui::controlHeight(ctx.compact));

    for (const ui::SectionInfo& info : all.subspan(first))
    {
        ImGui::PushID(info.label);
        {
            const ui::ScopedColor idle(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
            if (ImGui::Button("##Row", ImVec2(-1.0f, height)))
                ctx.state.toggleSection(info.id);
        }
        ImGui::PopID();

        const ImVec2 min  = ImGui::GetItemRectMin();
        const float  textY = min.y + (height - ImGui::GetTextLineHeight()) * 0.5f;
        ImDrawList*  dl   = ImGui::GetWindowDrawList();
        dl->AddText(ImVec2(min.x + ui::scaled(kIconX), textY), ImGui::GetColorU32(ImGuiCol_Text), info.icon);
        dl->AddText(ImVec2(min.x + ui::scaled(kTextX), textY), ImGui::GetColorU32(ImGuiCol_Text), info.label);
    }
}

} // namespace Sortly::sections
