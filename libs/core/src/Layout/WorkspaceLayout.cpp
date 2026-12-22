// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/WorkspaceLayout.hpp"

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
}

void WorkspaceLayout::draw(UiContext& ctx)
{
    // The viewport's position is not (0, 0) once windows can leave the main one.
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const std::vector<Rect> rects = solveLayout(m_Specs, { .width   = viewport->Size.x,
                                                           .height  = viewport->Size.y,
                                                           .scale   = System::getGlobalScale(),
                                                           .preview = ctx.state.preview, });

    for (std::size_t i = 0; i < m_Panels.size(); ++i)
    {
        if (rects[i].w <= 0.0f)
            continue;

        ImGui::SetCursorScreenPos(ImVec2(viewport->Pos.x + rects[i].x, viewport->Pos.y + rects[i].y));
        ctx.width  = rects[i].w;
        ctx.height = rects[i].h;
        m_Panels[i]->draw(ctx);
    }
}

} // namespace Sortly::ui::layout
