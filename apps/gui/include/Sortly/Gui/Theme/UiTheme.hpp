// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <imgui.h>

namespace Sortly::ui {

// Fonts are baked once in FontManager::load(); every one of them also contains the Lucide icons.
namespace fonts
{
    inline ImFont* Body    = nullptr; // regular text
    inline ImFont* Label   = nullptr; // small semibold, used for CAPS captions
    inline ImFont* Heading = nullptr; // semibold section / panel titles
    inline ImFont* Title   = nullptr; // app title
    inline ImFont* Value   = nullptr; // big statistic numbers
}

/// @brief Applies colors and metrics; sizes are scaled by the current global scale.
void applyTheme();

} // namespace Sortly::ui
