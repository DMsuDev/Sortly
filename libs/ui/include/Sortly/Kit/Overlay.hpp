// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <imgui.h>

#include <string_view>

namespace Sortly::ui {

/// @brief Styled replacements for ImGui::BeginTooltip / SetTooltip / BeginPopup: compact padding,
/// rounded corners and an accent border. End them with ImGui::EndTooltip() / ImGui::EndPopup().
[[nodiscard]] bool beginTooltip();
[[nodiscard]] bool beginPopup(const char* id);

void setTooltip(std::string_view text);
void setTooltip(const char* fmt, ...) IM_FMTARGS(1);

/// @brief A message under the header, centered, that lets the mouse through. Call every frame.
/// @param secondsLeft Counts down with the frame time; nothing is drawn once it reaches zero.
void drawNotice(std::string_view text, float& secondsLeft);

} // namespace Sortly::ui
