// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <imgui.h>

namespace Sortly::ui {

/// @brief Child that scrolls vertically, with its scrollbar in the window's right margin so the
/// content has the same width with or without it. Close it with ImGui::EndChild().
/// @param height As in ImGui::BeginChild(): 0 fills, negative leaves that much room below.
/// @param flags  Window flags of the child.
void beginScrollArea(const char* id, float height = 0.0f, ImGuiWindowFlags flags = ImGuiWindowFlags_None);

} // namespace Sortly::ui
