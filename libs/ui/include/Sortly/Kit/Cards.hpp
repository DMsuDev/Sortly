// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <imgui.h>

#include <string_view>

namespace Sortly::ui {

/// @brief Width a pill with @p text will occupy (for right alignment).
[[nodiscard]] float pillWidth(std::string_view text);

/// @brief Rounded tag, e.g. the algorithm name.
void pill(std::string_view text, const ImVec4& color);

/// @brief Opens a child drawn as a raised panel, with a shade and a shadow. Close it with ImGui::EndChild().
void beginPanel(const char* id, const ImVec2& size, const ImVec2& padding);

} // namespace Sortly::ui
