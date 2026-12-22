// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <imgui.h>

#include <map>
#include <string>
#include <variant>

namespace Sortly::ui {

/// @brief Theme values by section and key, detached from the libraries that own them.
struct ThemeSnapshot
{
    using StyleValue = std::variant<float, ImVec2>;

    std::map<std::string, std::map<std::string, ImVec4>>     colors;
    std::map<std::string, std::map<std::string, StyleValue>> styles;
};

} // namespace Sortly::ui
