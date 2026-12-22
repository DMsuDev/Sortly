// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <filesystem>
#include <optional>
#include <string>

struct GLFWwindow;

namespace Sortly {

/// @brief Shows the system's file picker for a .json file. Blocks until it closes.
[[nodiscard]] std::optional<std::filesystem::path> pickThemePath(GLFWwindow* owner);

/// @brief The file's text, cut one byte past ThemeManager::kMaxThemeBytes; empty when unreadable.
[[nodiscard]] std::string readThemeFile(const std::filesystem::path& path);

/// @brief The user's folder for imported themes; none when the environment does not name a home.
[[nodiscard]] std::optional<std::filesystem::path> userThemesFolder();

} // namespace Sortly
