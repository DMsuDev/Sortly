// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/WorkspaceLayout.hpp"

#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/System.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>

#include <utility>

namespace Sortly::ui::layout {

void WorkspaceLayout::add(std::unique_ptr<IPanel> panel, const PanelSpec& spec)
{
    m_Specs.push_back(spec);
    m_Panels.push_back(std::move(panel));
}

void WorkspaceLayout::clear() noexcept
{
    m_Panels.clear();
    m_Specs.clear();
}

void WorkspaceLayout::draw(UiContext& ctx)
{
    // The viewport's position is not (0, 0) once windows can leave the main one.
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const LayoutResult layout = solveLayout(m_Specs, { .width   = viewport->Size.x,
                                                       .height  = viewport->Size.y,
                                                       .scale   = System::getGlobalScale(),
                                                       .preview = ctx.state.preview,
                                                       .tab     = ctx.state.tab, });
    const std::vector<Rect>& rects = layout.panels;
    ctx.compact = layout.compact;

    for (std::size_t i = 0; i < m_Panels.size(); ++i)
    {
        if (rects[i].w <= 0.0f)
            continue;

        ImGui::SetCursorScreenPos(ImVec2(viewport->Pos.x + rects[i].x, viewport->Pos.y + rects[i].y));
        ctx.width  = rects[i].w;
        ctx.height = rects[i].h;
        m_Panels[i]->draw(ctx);
    }

    if (layout.tabBar.w > 0.0f) // ImGui would stretch an empty child over the window.
        drawTabBar(ctx.state, layout.tabBar, viewport->Pos);
}

void WorkspaceLayout::drawTabBar(UiState& state, const Rect& bar, const ImVec2& origin) const
{
    std::vector<const char*> names;
    for (const PanelSpec& spec : m_Specs)
        if (spec.region != Region::Top)
            names.push_back(spec.tab ? spec.tab : "");
    if (names.empty())
        return;

    const std::size_t active = state.tab < names.size() ? state.tab : 0;

    ImGui::SetCursorScreenPos(ImVec2(origin.x + bar.x, origin.y + bar.y));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, scaled(8.0f, 6.0f));
    ImGui::BeginChild("##Tabs", ImVec2(bar.w, bar.h),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();

    const float gap   = ImGui::GetStyle().ItemSpacing.x;
    const auto  count = static_cast<float>(names.size());
    const ImVec2 size((ImGui::GetContentRegionAvail().x - gap * (count - 1.0f)) / count,
                      ImGui::GetContentRegionAvail().y);
    { // The font must be popped before the child ends.
        const ScopedFont font(fonts::Body);

        for (std::size_t i = 0; i < names.size(); ++i)
        {
            if (i > 0)
                ImGui::SameLine();

            const ImVec4& accent = palette::getColor(palette::Color::Accent);
            const ScopedColor fill(ImGuiCol_Button, palette::withAlpha(accent, i == active ? 0.22f : 0.0f));
            const ScopedColor text(ImGuiCol_Text, i == active ? accent : palette::getColor(palette::Color::Muted));

            ImGui::PushID(static_cast<int>(i));
            if (ImGui::Button(names[i], size))
                state.tab = i;
            ImGui::PopID();
        }
    }

    ImGui::EndChild();
}

} // namespace Sortly::ui::layout
