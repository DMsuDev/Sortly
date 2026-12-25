// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Menu/Sections.hpp"
#include "Sortly/Model/Metric.hpp"
#include "Sortly/SortTypes.hpp"
#include "Sortly/UiContext.hpp"

#include <string>

namespace Sortly {

/// @brief Draws a section at the cursor: its title and its content, with fixed heights so the
/// window around it can be measured.
void drawSection(ui::Section section, UiContext& ctx);

/// @return Width the window of @p section asks for, in design pixels.
[[nodiscard]] float sectionWidth(ui::Section section);

/// @brief The speed slider alone, as wide and tall as the next item.
void drawSpeedSlider(RunSettings& settings);

/// @brief The array size slider alone. Releasing it rebuilds the runs.
void drawSizeSlider(RunSettings& settings, UiState& state);

/// @brief Speed and array size, one under the other.
void drawPlaybackSettings(RunSettings& settings, UiState& state, float width, bool touch);

/// @brief The integrated console: its toolbar and the log.
/// @param linesHeight As in ImGui::BeginChild(): 0 fills what is left.
void drawConsole(ConsoleView& view, float linesHeight, bool touch);

/// @brief The console in a window of its own, while it is detached. Call every frame.
void drawDetachedConsole(UiState& state);

/// @brief The metric without its unit, as written in @p width with the current font: every digit of a
/// count if they fit, a short form if they do not. Times are never shortened.
[[nodiscard]] std::string fittedMetric(const SortStatistics& stats, Metric metric, float width);

/// The content of each section, without its title.
namespace sections {

void algorithms(UiContext& ctx);
void results(UiContext& ctx);
void appearance(UiContext& ctx);
void shortcuts(UiContext& ctx);
void about(UiContext& ctx);
void menu(UiContext& ctx);

} // namespace sections

} // namespace Sortly
