// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Commands.hpp"
#include "Sortly/Menu/Sections.hpp"

#include <vigil/logging/log_level.h>

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace Sortly {

/// @brief What the console shows.
struct ConsoleView
{
    bool            detached = false; ///< In a window of its own.
    bool            follow   = true; ///< Keep the newest line in view while already at the bottom.
    vigil::LogLevel minLevel = vigil::LogLevel::Trace;
};

/// @brief UI state shared by all panels.
struct UiState
{
    std::vector<Command> queue; ///< Posted during a frame, executed at the start of the next one.
    ConsoleView console;
    ui::Section section     = ui::Section::None;       ///< What the floating window shows.
    ui::Section lastSection = ui::Section::Algorithms; ///< The one a key reopens.
    std::size_t railShown   = 0;                       ///< Sections the rail has room for; the menu lists the rest.
    float       anchorY     = 0.0f;                    ///< Screen height of the rail icon of the open section.
    bool        sidebarOpen = true;                    ///< Whether a wide window shows its side column.
    bool        compact     = false; ///< Whether the last frame was too narrow for the column.
    std::string notice;             ///< Shown under the header while noticeSeconds lasts.
    float       noticeSeconds = 0.0f;

    void post(AppCommand id, std::string arg = {}) { queue.push_back({ .id = id, .arg = std::move(arg) }); }

    /// @brief Shows @p next, or closes it if it is the one on screen.
    void toggleSection(ui::Section next)
    {
        // A console in a window of its own is closed rather than shown twice.
        if (next == ui::Section::Console && console.detached)
        {
            console.detached = false;
            return;
        }
        section = section == next ? ui::Section::None : next;
        // The menu and the playback settings are ways in, not places to come back to.
        if (ui::findSection(next) != nullptr)
            lastSection = next;
    }

    void closeSection() { section = ui::Section::None; }

    /// @return False if @p command is not about the floating window or the console.
    bool applyPanelCommand(AppCommand command)
    {
        switch (command)
        {
            case AppCommand::TogglePanel:
                if (!compact) // A wide window has a side column to show or hide.
                    sidebarOpen = !sidebarOpen;
                else if (section == ui::Section::None)
                    toggleSection(lastSection);
                else
                    closeSection();
                return true;
            case AppCommand::ClosePanel:
                closeSection();
                return true;
            case AppCommand::ToggleConsole:
                toggleSection(ui::Section::Console);
                return true;
            default:
                return false;
        }
    }

    void showNotice(std::string text)
    {
        constexpr float kNoticeSeconds = 5.0f;
        notice        = std::move(text);
        noticeSeconds = kNoticeSeconds;
    }
};

} // namespace Sortly
