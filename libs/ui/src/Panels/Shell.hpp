// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Kit/Flyout.hpp"
#include "Sortly/Layout/WorkspaceLayout.hpp"
#include "Sortly/Panels/IPanel.hpp"

#include <memory>

namespace Sortly {

class DockPanel;

/// @brief Everything inside the main window: the frame, what floats over it and the console when it
/// has a window of its own.
class Shell
{
public:
    /// @param topBar Passed in because it needs a platform window, which tests do not have.
    explicit Shell(std::unique_ptr<IPanel> topBar);

    /// @brief Call every frame. A @p minimized main window draws only what lives outside it.
    void draw(UiContext& ctx, bool minimized);

private:
    void drawWorkspace(UiContext& ctx);
    void drawFloating(UiContext& ctx);

    ui::layout::WorkspaceLayout m_Workspace;
    DockPanel*                  m_Dock = nullptr; // Owned by m_Workspace.
    ui::Flyout                  m_Sections{ "##Sections" };
    ui::Flyout                  m_Playback{ "##Playback" }; // Apart, so each moves from its own side.
};

} // namespace Sortly
