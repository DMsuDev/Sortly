// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Gui/System.hpp"

#include <imgui.h>
#include <cmath>
#include <concepts>

namespace Sortly::ui {

    template<typename T>
    concept Numeric = std::integral<T> || std::floating_point<T>;

    /// @brief Scales a design-time value to the current display DPI.
    [[nodiscard]] inline float  scaled(Numeric auto pixels) noexcept            { return static_cast<float>(pixels) * System::getGlobalScale(); }
    [[nodiscard]] inline ImVec2 scaled(Numeric auto x, Numeric auto y) noexcept { return { scaled(x), scaled(y) }; }
    [[nodiscard]] inline ImVec2 scaled(const ImVec2& size) noexcept             { return scaled(size.x, size.y); }

    /// @brief Scales and snaps to the nearest whole pixel (prevents blurry 1px lines and icons).
    [[nodiscard]] inline float  scaledPx(Numeric auto pixels) noexcept            { return std::round(scaled(pixels)); }
    [[nodiscard]] inline ImVec2 scaledPx(Numeric auto x, Numeric auto y) noexcept { return { scaledPx(x), scaledPx(y) }; }
    [[nodiscard]] inline ImVec2 scaledPx(const ImVec2& size) noexcept             { return scaledPx(size.x, size.y); }

} // namespace Sortly::ui

namespace Sortly::inline literals {

    [[nodiscard]] inline float operator""_scaled(long double pixels) noexcept        { return ui::scaled(pixels); }
    [[nodiscard]] inline float operator""_scaled(unsigned long long pixels) noexcept { return ui::scaled(pixels); }
    [[nodiscard]] inline float operator""_px(unsigned long long pixels) noexcept     { return ui::scaledPx(pixels); }

} // namespace Sortly::inline literals
