// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Model/Format.hpp"

#include <cstddef>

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

} // namespace Sortly::ui
