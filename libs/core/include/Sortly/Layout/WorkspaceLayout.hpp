// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Layout/LayoutSolver.hpp"
#include "Sortly/Panels/IPanel.hpp"

#include <memory>
#include <vector>

namespace Sortly::ui::layout {

/// @brief Owns the panels and draws each one where its PanelSpec puts it.
class WorkspaceLayout
{
public:
    void add(std::unique_ptr<IPanel> panel, const PanelSpec& spec);
    void clear() noexcept;

    /// @brief Draws every panel. Call inside the ImGui window that covers the main viewport.
    void draw(UiContext& ctx);

private:
    std::vector<PanelSpec>               m_Specs; // Same order as m_Panels.
    std::vector<std::unique_ptr<IPanel>> m_Panels;
};

} // namespace Sortly::ui::layout
