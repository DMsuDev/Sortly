// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Model/Cycle.hpp"

#include <algorithm>

namespace Sortly {

std::string nextInCycle(std::span<const std::string> names, std::string_view current)
{
    if (names.empty())
        return {};

    const auto found = std::ranges::find(names, current);
    if (found == names.end() || found + 1 == names.end())
        return names.front();
    return *(found + 1);
}

} // namespace Sortly
