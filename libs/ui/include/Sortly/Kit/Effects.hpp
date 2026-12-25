// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <imgui.h>

/// Soft depth and glow drawn into a draw list. Sizes are in screen pixels; all of them follow
/// ImGui's current alpha, so a disabled control fades with what is drawn under it.
namespace Sortly::ui {

/// @brief What every glow's opacity is multiplied by. Set it once per frame.
void setGlow(float factor);
[[nodiscard]] float currentGlow();

/// @brief Shadow around a rounded box, shifted down by @p offsetY. The box itself is left alone,
/// so it can be drawn before or after it.
void dropShadow(ImDrawList& list, const ImVec2& min, const ImVec2& max, float rounding, float spread, float offsetY);

/// @brief Colored halo around a rounded box, as strong as the glow level says.
/// @param alpha Opacity at the edge of the box at the medium level.
void glow(ImDrawList& list, const ImVec2& min, const ImVec2& max, float rounding, float spread, const ImVec4& color,
          float alpha, float offsetY = 0.0f);

/// @brief Elliptical light that fades to nothing at @p radius, as strong as the glow level says.
/// @param alpha Opacity at its center at the medium level.
void radialLight(ImDrawList& list, const ImVec2& center, const ImVec2& radius, const ImVec4& color, float alpha);

/// @brief Rounded box filled with a gradient from the top or the left. The alpha of @p from fills
/// all of it.
void gradientRect(ImDrawList& list, const ImVec2& min, const ImVec2& max, const ImVec4& from, const ImVec4& to,
                  float rounding, bool vertical);

} // namespace Sortly::ui
