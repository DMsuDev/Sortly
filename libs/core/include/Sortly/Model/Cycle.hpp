// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <span>
#include <string>
#include <string_view>

namespace Sortly {

/// @return The name after @p current, back to the first after the last one. The first if
/// @p current is not in @p names, and nothing if @p names is empty.
[[nodiscard]] std::string nextInCycle(std::span<const std::string> names, std::string_view current);

} // namespace Sortly
