// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/RunController.hpp"
#include "Sortly/RunSettings.hpp"
#include "Sortly/UiState.hpp"
#include "Sortly/Animation/RunVisuals.hpp"

#include <string_view>

namespace Sortly {

struct UiContext
{
    RunSettings& settings;
    const RunController& run; // Panels only read it; they post commands to change it.
    RunVisuals& visuals;
    UiState& state;

    float width  = 0.0f; // The place the workspace gave the panel.
    float height = 0.0f;

    bool compact = false; ///< The window is too narrow or short: one panel at a time.

    std::string_view systemName;            ///< For the About section.
    bool             canFullscreen = false; ///< The platform has a fullscreen to offer.
};

} // namespace Sortly
