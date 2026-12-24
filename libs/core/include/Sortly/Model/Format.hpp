// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include <string>

namespace Sortly::ui {

/// @brief Thousands-separated integer, e.g. 1234567 -> "1,234,567".
[[nodiscard]] std::string formatCount(std::uint64_t value);

/// @brief The same, shortened to three digits from 10,000 on, e.g. 1558494 -> "1.56M". For places
/// too narrow for every digit.
[[nodiscard]] std::string formatShortCount(std::uint64_t value);

} // namespace Sortly::ui
