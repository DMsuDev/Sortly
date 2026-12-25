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
constexpr float kRailStep    = 48.0f; // One icon and the space after it.
constexpr float kRailMargins = 16.0f; // Above the first and below the last.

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

RailFit fitRail(float height, std::size_t count)
{
    const auto slots = static_cast<std::size_t>(std::max(std::floor((height - kRailMargins) / kRailStep), 0.0f));
    if (count <= slots)
        return { .shown = count, .more = false };
    return { .shown = slots > 0 ? slots - 1 : 0, .more = true }; // "More" takes a slot itself.
}

} // namespace Sortly::ui
