// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/UiState.hpp"

#include <imgui.h>

namespace Sortly::ui {

/// @brief A window apart from the workspace, under the app's own flat header.
///
/// Where the platform allows it, this is an OS window of its own that can go anywhere on the desktop.
/// Elsewhere it floats inside the main one. Draw the content while the object is alive, and only if it
/// converts to true.
class ToolWindow
{
public:
    /// @param title Also the window's identity, so it must be unique.
    /// @param open Turns false from the close button or when the OS closes the window.
    /// @param designSize Size the first time it opens, in design pixels.
    ToolWindow(const char* title, bool& open, ImVec2 designSize, UiState& state);
    ~ToolWindow();

    ToolWindow(const ToolWindow&)            = delete;
    ToolWindow& operator=(const ToolWindow&) = delete;

    [[nodiscard]] explicit operator bool() const noexcept { return m_Visible; }

private:
    bool m_Visible = false;
    bool m_Body    = false; // The content region was begun and must be ended.
};

} // namespace Sortly::ui
