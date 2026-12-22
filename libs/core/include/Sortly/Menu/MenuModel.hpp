// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Commands.hpp"

#include <string>
#include <vector>

namespace Sortly::ui {

/// @brief One menu row. Its shortcut text is read from keyBindings() when it is drawn.
struct MenuItem
{
    std::string label;
    const char* icon = "";
    Command     command;
    bool        checked = false;
    bool        separated = false;              ///< A line sets it apart from the option above.
    const char* disabledReason = nullptr;       ///< Greys the option out; shown as its tooltip.
};

struct Menu
{
    const char*           label = "";
    std::vector<MenuItem> items;
};

/// @brief What the menus need to know about the application.
struct MenuContext
{
    bool                     fullscreen    = false;
    bool                     canFullscreen = false; ///< False on the Web, where the browser owns it.
    bool                     preview       = false;
    bool                     compact       = false; ///< No side panels to hide.
    bool                     smoothMotion  = false;
    bool                     consoleOpen   = false;
    bool                     settingsOpen  = false;
    bool                     shortcutsOpen = false;
    bool                     aboutOpen     = false;
    std::string              currentTheme;
    std::vector<std::string> themes;
};

/// @brief Every menu, as data. Add an option here and it appears wherever the menus are drawn.
[[nodiscard]] std::vector<Menu> buildMenus(const MenuContext& context);

} // namespace Sortly::ui
