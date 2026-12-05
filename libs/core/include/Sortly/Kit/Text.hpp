// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <imgui.h>

#include <cstdint>
#include <string>
#include <string_view>

namespace Sortly::ui {

/// @brief Thousands-separated integer, e.g. 1234567 -> "1,234,567".
[[nodiscard]] std::string formatCount(std::uint64_t value);

/// @brief Draws @p text horizontally centered in the remaining width of the current line.
void centeredText(std::string_view text, const ImVec4& color, ImFont* font = nullptr);

/// @brief Draws @p text flush with the right edge of the remaining width of the current line.
void rightAlignedText(std::string_view text, const ImVec4& color);

/// @brief Puts @p text at the right edge of the current line (SameLine), no allocation.
void rightAlignedOnLine(std::string_view text, const ImVec4& color);

/// @brief Small caps caption with an accent icon: [icon] LABEL.
void sectionLabel(std::string_view icon, std::string_view label);

} // namespace Sortly::ui
