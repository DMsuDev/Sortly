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
    view.items.push_back({ .label   = "Preview mode",
                           .icon    = ICON_EYE,
                           .command = { .id = AppCommand::TogglePreview, .arg = {} },
                           .checked = context.preview, });
    view.items.push_back({ .label   = "Smooth animations",
                           .icon    = ICON_ACTIVITY,
                           .command = { .id = AppCommand::ToggleSmoothMotion, .arg = {} },
                           .checked = context.smoothMotion, });
    view.items.push_back({ .label     = "Bars view",
                           .icon      = ICON_CHART,
                           .command   = { .id = AppCommand::ShowBars, .arg = {} },
                           .checked   = context.chart == ChartView::Bars,
                           .separated = true, });
    view.items.push_back({ .label   = "Lines view",
                           .icon    = ICON_CHART_LINE,
                           .command = { .id = AppCommand::ShowLines, .arg = {} },
                           .checked = context.chart == ChartView::Lines, });
    view.items.push_back({ .label   = "Heatmap view",
                           .icon    = ICON_GRID_3X3,
                           .command = { .id = AppCommand::ShowHeatmap, .arg = {} },
                           .checked = context.chart == ChartView::Heatmap, });

    Menu themes{ .label = "Themes", .items = {} };
    for (const std::string& name : context.themes)
        themes.items.push_back({ .label   = name,
                                 .icon    = ICON_SUN_MOON,
                                 .command = { .id = AppCommand::ApplyTheme, .arg = name },
                                 .checked = name == context.currentTheme, });

    themes.items.push_back({ .label     = "Import theme...",
                             .icon      = ICON_IMPORT,
                             .command   = { .id = AppCommand::ImportTheme, .arg = {} },
                             .separated = true, });

    Menu tools{ .label = "Tools", .items = {} };
    tools.items.push_back({ .label   = "Integrated console",
                            .icon    = ICON_TERMINAL,
                            .command = { .id = AppCommand::ToggleConsole, .arg = {} },
                            .checked = context.consoleOpen, });
    tools.items.push_back({ .label          = "Dev Tools",
                            .icon           = ICON_CPU,
                            .command        = {},
                            .separated      = true,
                            .disabledReason = "Work in progress", });

    Menu help{ .label = "Help", .items = {} };
    help.items.push_back({ .label   = "Keyboard shortcuts",
                           .icon    = ICON_KEYBOARD,
                           .command = { .id = AppCommand::ToggleShortcuts, .arg = {} },
                           .checked = context.shortcutsOpen, });
    help.items.push_back({ .label   = "About Sortly",
                           .icon    = ICON_INFO,
                           .command = { .id = AppCommand::ToggleAbout, .arg = {} },
                           .checked = context.aboutOpen, });

    return { std::move(view), std::move(themes), std::move(tools), std::move(help) };
}

} // namespace Sortly::ui
