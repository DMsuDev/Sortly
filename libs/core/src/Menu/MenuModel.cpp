// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Menu/MenuModel.hpp"

#include "Sortly/Icons.hpp"

#include <utility>

namespace Sortly::ui {

std::vector<Menu> buildMenus(const MenuContext& context)
{
    Menu view{ .label = "View", .items = {} };
    if (context.canFullscreen)
        view.items.push_back({ .label   = "Fullscreen",
                               .icon    = ICON_FULLSCREEN,
                               .command = { .id = AppCommand::ToggleFullscreen, .arg = {} },
                               .checked = context.fullscreen, });
    if (!context.compact)
        view.items.push_back({ .label   = "Preview mode",
                               .icon    = ICON_EYE,
                               .command = { .id = AppCommand::TogglePreview, .arg = {} },
                               .checked = context.preview, });
    view.items.push_back({ .label   = "Smooth bar motion",
                           .icon    = ICON_ACTIVITY,
                           .command = { .id = AppCommand::ToggleSmoothMotion, .arg = {} },
                           .checked = context.smoothMotion, });

    Menu themes{ .label = "Themes", .items = {} };
    for (const std::string& name : context.themes)
        themes.items.push_back({ .label   = name,
                                 .icon    = ICON_SUN_MOON,
                                 .command = { .id = AppCommand::ApplyTheme, .arg = name },
                                 .checked = name == context.currentTheme, });

    return { std::move(view), std::move(themes) };
}

} // namespace Sortly::ui
