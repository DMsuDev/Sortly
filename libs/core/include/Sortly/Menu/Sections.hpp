// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Layout/Distribution.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

namespace Sortly::ui {

/// @brief What a floating window can show. Menu lists the sections; Playback holds speed and size.
enum class Section : std::uint8_t
{
    None,
    Algorithms,
    Results,
    Appearance,
    Console,
    Shortcuts,
    About,
    Menu,
    Playback,
};

/// @brief One entry of the rail and of the menu.
struct SectionInfo
{
    Section     id;
    const char* label;
    const char* icon;
    bool        tool; ///< Grouped at the bottom, apart from what changes the charts.
};

/// @brief Every section, most important first. Add one here and it appears in the rail and the menu.
[[nodiscard]] std::span<const SectionInfo> sections();

/// @brief The sections the rail and the menu offer: those @p distribution does not already show.
[[nodiscard]] std::span<const SectionInfo> sections(const layout::Distribution& distribution);

/// @return The entry of @p section, or nullptr for None, Menu and Playback.
[[nodiscard]] const SectionInfo* findSection(Section section);

// The rail is a card only as tall as its buttons. All in design pixels.
inline constexpr float kRailItemHeight = 72.0f; ///< An icon in its tile, over its name.
inline constexpr float kRailItemGap    = 4.0f;
inline constexpr float kRailPadding    = 8.0f;  ///< Above the first button and below the last.
inline constexpr float kRailDivider    = 13.0f; ///< Holds the line that sets "More" apart.

/// @return Height of the rail with @p shown sections above its "More" button.
[[nodiscard]] float railHeight(std::size_t shown);

/// @brief How many of @p count sections the rail has room for, above its "More" button.
/// @param height Room for the rail, in design pixels.
[[nodiscard]] std::size_t fitRail(float height, std::size_t count);

} // namespace Sortly::ui
