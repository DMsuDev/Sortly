// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Commands.hpp"

#include <vigil/logging/log_level.h>

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace Sortly {

/// @brief What the console window shows.
struct ConsoleView
{
    bool            open     = false;
    bool            follow   = true; ///< Keep the newest line in view while already at the bottom.
    vigil::LogLevel minLevel = vigil::LogLevel::Trace;
};

/// @brief UI state shared by all panels.
struct UiState
{
    std::vector<Command> queue; ///< Posted during a frame, executed at the start of the next one.
    bool preview = false;       ///< Only the header and the charts are on screen.
    std::size_t tab = 0;        ///< Panel on screen when the window is too narrow for all of them.
    ConsoleView console;
    bool settingsOpen  = false;
    bool shortcutsOpen = false;
    bool aboutOpen     = false;
    std::string notice;             ///< Shown under the header while noticeSeconds lasts.
    float       noticeSeconds = 0.0f;

    void post(AppCommand id, std::string arg = {}) { queue.push_back({ .id = id, .arg = std::move(arg) }); }

    void showNotice(std::string text)
    {
        constexpr float kNoticeSeconds = 5.0f;
        notice        = std::move(text);
        noticeSeconds = kNoticeSeconds;
    }
};

} // namespace Sortly
