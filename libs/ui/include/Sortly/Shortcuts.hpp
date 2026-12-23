// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/UiState.hpp"

#include <imgui.h>

#include <span>

namespace Sortly::ui {

/// @brief One keyboard shortcut.
struct KeyBinding
{
    ImGuiKeyChord chord   = ImGuiKey_None;
    AppCommand    command = AppCommand::None;
    const char*   label   = "";   ///< How tooltips and menus name it.
    const char*   action  = "";   ///< What it does, for the shortcuts window.
    bool          repeat = false; ///< Holding the key repeats the command.
};

/// @brief Every shortcut. The keyboard, tooltips and menus all read this list.
[[nodiscard]] std::span<const KeyBinding> keyBindings();

/// @return The label of the key that runs @p command, or "" if it has none.
[[nodiscard]] const char* shortcutLabel(AppCommand command);

/// @brief Posts the command of every shortcut pressed this frame. Modifiers must match exactly.
void postShortcuts(UiState& state);

} // namespace Sortly::ui
