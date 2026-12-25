// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Animation/Tween.hpp"
#include "Sortly/Layout/FlyoutPlacement.hpp"

#include <functional>
#include <string>

namespace Sortly::ui {

/// @brief A window that floats over the workspace: it slides in from a side, changes size when it
/// shows something else and slides out again. It shows numbered pages, so it serves anything.
class Flyout
{
public:
    /// @brief Where it goes, in ImGui screen coordinates.
    struct Place
    {
        layout::FlyoutSide side    = layout::FlyoutSide::Left;
        layout::Rect       bounds;           ///< Room it may cover.
        float              anchorY = 0.0f;   ///< Height of the icon that opened it.
        float              width   = 0.0f;
        bool               veil    = false;  ///< Dim everything behind it; pressing there asks to close.
    };

    /// @param id Name of the window; each instance needs its own.
    explicit Flyout(const char* id);

    /// @brief Call every frame. @p page 0 closes it; @p content draws the given page and keeps being
    /// called while the window slides away.
    /// @return True if the veil was pressed.
    bool draw(int page, const Place& place, bool animate, const std::function<void(int)>& content);

    /// @return True while anything of it is on screen, closing included.
    [[nodiscard]] bool visible() const { return m_Page != 0; }

private:
    [[nodiscard]] bool drawVeil(bool closing);
    void drawWindow(bool closing, const std::function<void(int)>& content);

    std::string m_Id;
    std::string m_VeilId;

    Place m_Place;         // The last one while open, so it leaves from where it was.
    int   m_Page    = 0;   // On screen; 0 when gone.
    float m_Content = 0.0f; // Height of the page, measured on the last frame; 0 until then.

    animation::Tween m_Slide; // 0 out, 1 in place.
    animation::Tween m_Alpha;
    animation::Tween m_PageAlpha;
    animation::Tween m_Top;
    animation::Tween m_Height;
};

} // namespace Sortly::ui
