// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

struct GLFWwindow;

namespace Sortly {

/// @brief Gives @p window the Sortly icon where the executable cannot provide it (X11).
void setAppIcon(GLFWwindow* window) noexcept;

} // namespace Sortly
