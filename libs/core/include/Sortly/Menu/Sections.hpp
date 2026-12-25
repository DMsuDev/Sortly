// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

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

/// @return The entry of @p section, or nullptr for None, Menu and Playback.
[[nodiscard]] const SectionInfo* findSection(Section section);

/// @brief How many icons the rail shows before the rest move behind "More".
struct RailFit
{
    std::size_t shown = 0;
    bool        more  = false; ///< The rail ends in a button that lists the ones left out.
};

/// @param height Of the rail, in design pixels.
[[nodiscard]] RailFit fitRail(float height, std::size_t count);

} // namespace Sortly::ui
