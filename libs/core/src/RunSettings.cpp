// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/RunSettings.hpp"

#include <algorithm>

namespace Sortly {

RunSettings::RunSettings()
{
    reshuffle();

    for (const auto& info : sortrace::algorithms())
    {
        if (algorithms.size() >= kDefaultAlgorithms)
            break;
        toggle(info.type);
    }
}

bool RunSettings::isSelected(SortAlgorithmType type) const
{
    return std::ranges::find(algorithms, type, &SelectedAlgorithm::type) != algorithms.end();
}

bool RunSettings::toggle(SortAlgorithmType type)
{
    const auto found = std::ranges::find(algorithms, type, &SelectedAlgorithm::type);
    if (found != algorithms.end())
    {
        if (algorithms.size() == 1)
            return false;
        algorithms.erase(found);
        return true;
    }

    if (full())
        return false;

    std::uint8_t color = 0;
    while (std::ranges::find(algorithms, color, &SelectedAlgorithm::color) != algorithms.end())
        ++color;
    algorithms.push_back({ .type = type, .color = color });
    return true;
}

} // namespace Sortly
