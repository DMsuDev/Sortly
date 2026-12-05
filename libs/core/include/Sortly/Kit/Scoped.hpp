// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <imgui.h>

namespace Sortly::ui {

[[nodiscard]] inline ImU32 toU32(const ImVec4& color) noexcept
{
    return ImGui::ColorConvertFloat4ToU32(color);
}

/// @brief Pushes a font for its lifetime. A null font pushes nothing.
class ScopedFont
{
public:
    explicit ScopedFont(ImFont* font) : m_Pushed(font != nullptr)
    {
        if (m_Pushed)
            ImGui::PushFont(font);
    }
    ~ScopedFont()
    {
        if (m_Pushed)
            ImGui::PopFont();
    }

    ScopedFont(const ScopedFont&)            = delete;
    ScopedFont& operator=(const ScopedFont&) = delete;

private:
    bool m_Pushed;
};

/// @brief Pushes a style color for its lifetime; @p enabled = false makes it a no-op,
/// so conditional colors need no matching `if` around the pop.
class ScopedColor
{
public:
    ScopedColor(ImGuiCol slot, const ImVec4& color, bool enabled = true) : m_Enabled(enabled)
    {
        if (m_Enabled)
            ImGui::PushStyleColor(slot, color);
    }
    ~ScopedColor()
    {
        if (m_Enabled)
            ImGui::PopStyleColor();
    }

    ScopedColor(const ScopedColor&)            = delete;
    ScopedColor& operator=(const ScopedColor&) = delete;

private:
    bool m_Enabled;
};

} // namespace Sortly::ui
