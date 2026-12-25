// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <imgui.h>

#include <string_view>

namespace Sortly::ui {

/// Tinted is the look of a button whose window is open.
enum class ButtonKind { Primary, Secondary, Tinted };

/// @brief Height of a compact toolbar button: one line of the body font plus padding, so it
/// follows the font instead of a hard-coded pixel count.
[[nodiscard]] float compactButtonHeight();

/// @brief Height of a control: large enough for a finger on touch, compact otherwise.
[[nodiscard]] float controlHeight(bool touch);

/// @brief Filled rounded button. Primary shades from the primary color to the accent's end and
/// glows, Secondary is a neutral surface. A transparent button color stays transparent.
/// @param font Defaults to the heading font; pass a smaller one for compact layouts.
bool iconButton(const char* label, const ImVec2& size, ButtonKind kind = ButtonKind::Secondary,
                ImFont* font = nullptr);

/// @brief Selectable row: a circle, a name and a short detail on the right.
/// @param label Visible text, also the ID.
/// @param selected Fills the circle and outlines the row.
/// @param accent Colors the circle, fill and outline of a selected row.
bool chip(const char* label, std::string_view detail, bool selected, const ImVec4& accent, const ImVec2& size);

/// @brief Size of a switch with @p label; use it to align the control.
[[nodiscard]] ImVec2 toggleSwitchSize(std::string_view label);

/// @brief Label and on/off switch drawn as one button.
/// @param on What the switch shows; the caller owns the value and changes it.
/// @param minSize Makes it a row of at least this size, with the switch at its right end.
/// @return True if it was clicked.
bool toggleSwitch(const char* id, std::string_view label, bool on, const ImVec2& minSize = ImVec2(0.0f, 0.0f));

/// @brief Draws an icon glyph centered in the rectangle from @p min to @p max, over the last item.
void drawCenteredIcon(const char* icon, ImVec2 min, ImVec2 max, ImU32 color, ImFont* font);

/// @brief Flat, icon-only button of a window header. A close button turns red under the pointer.
bool windowButton(const char* id, const char* tooltip, const char* icon, const ImVec2& size, bool isClose = false);

} // namespace Sortly::ui
