// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Model/Format.hpp"

#include <cstddef>
#include <cstdio>

namespace Sortly::ui {

std::string formatCount(std::uint64_t value)
{
    std::string digits = std::to_string(value);
    const std::size_t commas = (digits.size() - 1) / 3;
    if (commas > 0)
        digits.reserve(digits.size() + commas);

    for (std::size_t i = digits.size(); i > 3; i -= 3)
        digits.insert(i - 3, ",");
    return digits;
}

std::string formatShortCount(std::uint64_t value)
{
    if (value < 10'000)
        return formatCount(value);

    double shortened = static_cast<double>(value) / 1'000.0;
    char   suffix    = 'K';
    if (shortened >= 999.5) // Would round up to "1000K".
    {
        shortened /= 1'000.0;
        suffix = 'M';
    }

    // Three digits in all, counting the rounding snprintf is about to do.
    int decimals = 0;
    if (shortened < 9.995)
        decimals = 2;
    else if (shortened < 99.95)
        decimals = 1;
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.*f%c", decimals, shortened, suffix);
    return buffer;
}

} // namespace Sortly::ui
