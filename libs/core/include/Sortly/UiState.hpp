// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Commands.hpp"

#include <string>
#include <utility>
#include <vector>

namespace Sortly {

/// @brief UI state shared by all panels.
struct UiState
{
    std::vector<Command> queue; ///< Posted during a frame, executed at the start of the next one.
    bool preview = false;       ///< Only the header and the charts are on screen.

    void post(AppCommand id, std::string arg = {}) { queue.push_back({ .id = id, .arg = std::move(arg) }); }
};

} // namespace Sortly
