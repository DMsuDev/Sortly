// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>
#include <string>

namespace Sortly::ui {

/// @brief Thousands-separated integer, e.g. 1234567 -> "1,234,567".
[[nodiscard]] std::string formatCount(std::uint64_t value);

} // namespace Sortly::ui
