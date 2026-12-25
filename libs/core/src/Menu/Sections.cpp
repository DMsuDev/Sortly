// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Menu/Sections.hpp"

#include "Sortly/Icons.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace Sortly::ui {

namespace {

constexpr auto kSections = std::to_array<SectionInfo>({
    { .id = Section::Algorithms, .label = "Algorithms", .icon = ICON_LIST, .tool = false },
    { .id = Section::Results, .label = "Results", .icon = ICON_TROPHY, .tool = false },
    { .id = Section::Appearance, .label = "Appearance", .icon = ICON_SUN_MOON, .tool = false },
    { .id = Section::Console, .label = "Integrated console", .icon = ICON_TERMINAL, .tool = true },
    { .id = Section::Shortcuts, .label = "Keyboard shortcuts", .icon = ICON_KEYBOARD, .tool = true },
    { .id = Section::About, .label = "About Sortly", .icon = ICON_INFO, .tool = true },
});

// Design pixels.
constexpr float kRailStep    = 62.0f; // One button and the gap after it.
constexpr float kRailGap     = 6.0f;
constexpr float kRailPadding = 16.0f; // Above the first and below the last.

} // namespace

std::span<const SectionInfo> sections()
{
    return kSections;
}

const SectionInfo* findSection(Section section)
{
    const auto found = std::ranges::find(kSections, section, &SectionInfo::id);
    return found != kSections.end() ? &*found : nullptr;
}

std::size_t fitRail(float height, std::size_t count)
{
    const float room  = std::max(height - kRailPadding + kRailGap, 0.0f);
    const auto  slots = static_cast<std::size_t>(std::floor(room / kRailStep));
    return std::min(count, slots > 0 ? slots - 1 : 0); // "More" takes a slot itself.
}

} // namespace Sortly::ui
