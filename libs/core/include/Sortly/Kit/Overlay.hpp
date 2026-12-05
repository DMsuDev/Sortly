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

} // namespace Sortly::ui
