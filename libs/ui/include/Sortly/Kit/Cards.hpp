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

/// @brief Statistic tile: tinted icon badge, caption and a big value (with optional unit).
void statCard(std::string_view icon, std::string_view label, std::string_view value,
              std::string_view unit, const ImVec4& color, const ImVec2& size);

/// @brief Slim rounded progress bar; @p color defaults to the accent.
void progressBar(float fraction, float height = 6.0f, const ImVec4* color = nullptr);

/// @brief Radial glow in the top-left corner of the current window: a quarter disc that fades
/// to transparent, clipped to the rounded corner. Draw it before the window's content.
/// @param min       Top-left corner of the card, in screen space.
/// @param radius    Distance at which the glow has fully faded.
/// @param rounding  Corner radius of the card.
/// @param peakAlpha Opacity at the corner itself.
void cornerGlow(const ImVec2& min, float radius, float rounding, const ImVec4& color, float peakAlpha);

} // namespace Sortly::ui
