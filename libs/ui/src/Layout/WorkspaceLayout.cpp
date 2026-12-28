// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/WorkspaceLayout.hpp"

#include "Sortly/Layout/Distribution.hpp"
#include "Sortly/System.hpp"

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
    m_Rects.clear();
}

void WorkspaceLayout::draw(UiContext& ctx)
{
    // The viewport's position is not (0, 0) once windows can leave the main one.
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    // The solver drops the column of a compact window by itself.
    const Distribution& shown = distributionFor(false, ctx.state.sidebarOpen);
    const LayoutInput input{ .width   = viewport->Size.x,
                             .height  = viewport->Size.y,
                             .scale   = System::getGlobalScale(),
                             .sidebar = shown.sidebarAlgorithms || shown.sidebarArray, };

    // Twice: how tall a bottom panel has to be depends on the width it is given.
    std::vector<PanelSpec> specs  = m_Specs;
    LayoutResult           layout = solveLayout(specs, input);
    for (std::size_t i = 0; i < m_Panels.size(); ++i)
    {
        if (specs[i].region != Region::Bottom)
            continue;
        const float height = m_Panels[i]->preferredHeight(layout.panels[i].w, layout.compact);
        if (height > 0.0f)
            specs[i].size = height / input.scale;
    }
    layout      = solveLayout(specs, input);
    ctx.compact = layout.compact;

    m_Rects = layout.panels;
    for (std::size_t i = 0; i < m_Panels.size(); ++i)
    {
        Rect& rect = m_Rects[i];
        rect.x += viewport->Pos.x;
        rect.y += viewport->Pos.y;
        if (rect.w <= 0.0f)
            continue;

        ImGui::SetCursorScreenPos(ImVec2(rect.x, rect.y));
        ctx.width  = rect.w;
        ctx.height = rect.h;
        m_Panels[i]->draw(ctx);
    }
}

Rect WorkspaceLayout::rect(Region region) const
{
    for (std::size_t i = 0; i < m_Rects.size(); ++i)
        if (m_Specs[i].region == region)
            return m_Rects[i];
    return {};
}

} // namespace Sortly::ui::layout
