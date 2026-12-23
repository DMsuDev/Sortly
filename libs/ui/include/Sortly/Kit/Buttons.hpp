// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <imgui.h>

#include <string_view>

namespace Sortly::ui {

enum class ButtonKind { Primary, Secondary };

/// @brief Calculates the button size for a button with @p label and optional @p font.
[[nodiscard]] ImVec2 calculateButtonSize(std::string_view label, ImFont* font = nullptr);

/// @brief Height of a compact toolbar button: one line of the body font plus padding, so it
/// follows the font instead of a hard-coded pixel count.
[[nodiscard]] float compactButtonHeight();

/// @brief Filled rounded button. Primary uses the accent color, Secondary a neutral surface.
/// @param font Defaults to the heading font; pass a smaller one for compact layouts.
bool iconButton(const char* label, const ImVec2& size, ButtonKind kind = ButtonKind::Secondary,
                ImFont* font = nullptr);

/// @brief Selectable row: a circle, a name and a short detail on the right.
/// @param label Visible text, also the ID.
/// @param badge Number shown in the filled circle of a selected row; 0 means not selected.
/// @param accent Colors the circle, fill and outline of a selected row.
bool chip(const char* label, std::string_view detail, int badge, const ImVec4& accent, const ImVec2& size);

/// @brief Width a pill with @p label and @p icon needs; use it to size and align the button.
[[nodiscard]] float pillButtonWidth(std::string_view label, std::string_view icon);

/// @brief Tinted pill button: [Icon] label, content centered. Reads as a labeled action,
/// unlike the flat, icon-only buttons.
/// @param id Unique within the ID stack, e.g. "##Fullscreen".
bool pillButton(const char* id, std::string_view label, std::string_view icon, const ImVec4& tint, const ImVec2& size);

/// @brief Size of a switch with @p label; use it to align the control.
[[nodiscard]] ImVec2 toggleSwitchSize(std::string_view label);

/// @brief Label and on/off switch drawn as one button.
/// @param on What the switch shows; the caller owns the value and changes it.
/// @return True if it was clicked.
bool toggleSwitch(const char* id, std::string_view label, bool on);

/// @brief Thin vertical separator that occupies @p height on the current line (draws 60% of it).
void verticalDivider(float height);

/// @brief Draws an icon glyph centered in the rectangle from @p min to @p max, over the last item.
void drawCenteredIcon(const char* icon, ImVec2 min, ImVec2 max, ImU32 color, ImFont* font);

/// @brief Flat, icon-only button of a window header. A close button turns red under the pointer.
bool windowButton(const char* id, const char* tooltip, const char* icon, const ImVec2& size, bool isClose = false);

} // namespace Sortly::ui
