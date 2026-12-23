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

/// @brief The values of @p to, blended from @p from by @p t in [0, 1]. Automatic colors (alpha
/// below zero) and values @p from lacks are not blended.
[[nodiscard]] ThemeSnapshot mix(const ThemeSnapshot& from, const ThemeSnapshot& to, float t);

/// @brief A timed, eased blend between two snapshots.
class ThemeTransition
{
public:
    /// @param seconds Must be positive.
    ThemeTransition(ThemeSnapshot from, ThemeSnapshot to, float seconds);

    /// @return The values after @p deltaTime more seconds.
    [[nodiscard]] ThemeSnapshot advance(float deltaTime);

    [[nodiscard]] bool done() const noexcept { return m_Elapsed >= m_Seconds; }

private:
    ThemeSnapshot m_From;
    ThemeSnapshot m_To;
    float         m_Seconds = 0.0f;
    float         m_Elapsed = 0.0f;
};

} // namespace Sortly::ui
