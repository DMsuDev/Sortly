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
    { .id = Section::Algorithms, .label = "Algorithms", .shortLabel = "Algorithms", .icon = ICON_LIST, .tool = false },
    { .id = Section::Results, .label = "Results", .shortLabel = "Results", .icon = ICON_TROPHY, .tool = false },
    { .id = Section::Appearance, .label = "Appearance", .shortLabel = "Appearance", .icon = ICON_SUN_MOON, .tool = false },
    { .id = Section::Console, .label = "Integrated console", .shortLabel = "Console", .icon = ICON_TERMINAL, .tool = true },
    { .id = Section::Shortcuts, .label = "Keyboard shortcuts", .shortLabel = "Shortcuts", .icon = ICON_KEYBOARD, .tool = true },
    { .id = Section::About, .label = "About Sortly", .shortLabel = "About", .icon = ICON_INFO, .tool = true },
});

} // namespace

std::span<const SectionInfo> sections()
{
    return kSections;
}

std::span<const SectionInfo> sections(const layout::Distribution& distribution)
{
    // Algorithms is the first entry, so leaving it out is a shorter span.
    static_assert(kSections.front().id == Section::Algorithms);
    return sections().subspan(distribution.sidebarAlgorithms ? 1 : 0);
}

const SectionInfo* findSection(Section section)
{
    const auto found = std::ranges::find(kSections, section, &SectionInfo::id);
    return found != kSections.end() ? &*found : nullptr;
}

float railHeight(std::size_t shown)
{
    const float more = kRailPadding * 2.0f + kRailItemHeight;
    return shown == 0 ? more
                      : more + static_cast<float>(shown) * (kRailItemHeight + kRailItemGap) + kRailDivider;
}

std::size_t fitRail(float height, std::size_t count)
{
    // With nothing to hold, "More" leaves its place to the last section.
    if (count > 0 && height >= railHeight(count - 1))
        return count;

    const float room = std::max(height - railHeight(0) - kRailDivider, 0.0f);
    return std::min(count, static_cast<std::size_t>(std::floor(room / (kRailItemHeight + kRailItemGap))));
}

} // namespace Sortly::ui
