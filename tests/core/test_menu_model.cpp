// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Menu/MenuModel.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

using namespace Sortly;

namespace {

ui::MenuContext context()
{
    return { .canFullscreen = true, .smoothMotion = true, .currentTheme = "Light", .themes = { "Dark", "Light" } };
}

} // namespace

TEST(MenuModelTest, ListsViewThemesToolsAndHelp)
{
    const auto menus = ui::buildMenus(context());

    ASSERT_EQ(menus.size(), 4u);
    EXPECT_STREQ(menus[0].label, "View");
    EXPECT_STREQ(menus[1].label, "Themes");
    EXPECT_STREQ(menus[2].label, "Tools");
    EXPECT_STREQ(menus[3].label, "Help");
}

TEST(MenuModelTest, OffersEveryThemeAndChecksTheCurrentOne)
{
    const auto menus = ui::buildMenus(context());

    ASSERT_EQ(menus.size(), 4u);
    const auto& themes = menus[1].items;
    ASSERT_EQ(themes.size(), 3u); // The two themes and the import option.
    EXPECT_EQ(themes[0].command.id, AppCommand::ApplyTheme);
    EXPECT_EQ(themes[0].command.arg, "Dark");
    EXPECT_FALSE(themes[0].checked);
    EXPECT_TRUE(themes[1].checked);
}

TEST(MenuModelTest, ChecksFollowTheState)
{
    ui::MenuContext off = context();
    off.fullscreen      = true;
    off.smoothMotion    = false;

    const auto menus = ui::buildMenus(off);

    ASSERT_EQ(menus.size(), 4u);
    ASSERT_EQ(menus[0].items.size(), 6u);
    EXPECT_EQ(menus[0].items[0].command.id, AppCommand::ToggleFullscreen);
    EXPECT_TRUE(menus[0].items[0].checked);
    EXPECT_EQ(menus[0].items[2].command.id, AppCommand::ToggleSmoothMotion);
    EXPECT_FALSE(menus[0].items[2].checked);
}

TEST(MenuModelTest, HidesFullscreenWhereTheAppCannotToggleIt)
{
    ui::MenuContext web = context();
    web.canFullscreen   = false;

    const auto menus = ui::buildMenus(web);

    ASSERT_EQ(menus.size(), 4u);
    ASSERT_EQ(menus[0].items.size(), 5u);
    EXPECT_EQ(menus[0].items[0].command.id, AppCommand::TogglePreview);
}

TEST(MenuModelTest, ViewOffersPreviewModeAndShowsWhetherItIsOn)
{
    ui::MenuContext on = context();
    on.preview         = true;
    const auto menus   = ui::buildMenus(on);

    ASSERT_FALSE(menus.empty());
    const auto preview = std::ranges::find(menus[0].items, AppCommand::TogglePreview,
                                           [](const ui::MenuItem& item) { return item.command.id; });
    ASSERT_NE(preview, menus[0].items.end());
    EXPECT_TRUE(preview->checked);
}

TEST(MenuModelTest, ToolsOpensTheConsoleAndChecksItWhileOpen)
{
    ui::MenuContext open = context();
    open.consoleOpen     = true;
    const auto menus     = ui::buildMenus(open);

    ASSERT_EQ(menus.size(), 4u);
    const auto& tools = menus[2].items;
    ASSERT_EQ(tools.size(), 2u); // The console and the disabled Dev Tools.
    EXPECT_EQ(tools[0].command.id, AppCommand::ToggleConsole);
    EXPECT_TRUE(tools[0].checked);
}

TEST(MenuModelTest, DevToolsIsDisabledWithItsReasonAndNoCommand)
{
    const auto menus = ui::buildMenus(context());

    ASSERT_EQ(menus.size(), 4u);
    const ui::MenuItem& devTools = menus[2].items.back();
    EXPECT_EQ(devTools.label, "Dev Tools");
    EXPECT_STREQ(devTools.disabledReason, "Work in progress");
    EXPECT_EQ(devTools.command.id, AppCommand::None);
}

TEST(MenuModelTest, HelpOffersTheShortcutsAndAbout)
{
    const auto menus = ui::buildMenus(context());

    ASSERT_EQ(menus.size(), 4u);
    const auto& help = menus[3].items;
    ASSERT_EQ(help.size(), 2u);
    EXPECT_EQ(help[0].command.id, AppCommand::ToggleShortcuts);
    EXPECT_EQ(help[1].command.id, AppCommand::ToggleAbout);
}

TEST(MenuModelTest, EveryEnabledOptionHasACommand)
{
    for (const ui::Menu& menu : ui::buildMenus(context()))
        for (const ui::MenuItem& item : menu.items)
            EXPECT_TRUE(item.disabledReason != nullptr || item.command.id != AppCommand::None) << item.label;
}

TEST(MenuModelTest, ThemesEndsWithImportSetApart)
{
    const auto menus = ui::buildMenus(context());

    const ui::MenuItem& last = menus[1].items.back();
    EXPECT_EQ(last.command.id, AppCommand::ImportTheme);
    EXPECT_TRUE(last.separated);
}

TEST(MenuModelTest, ViewOffersEveryChartAndChecksTheActiveOne)
{
    ui::MenuContext lines = context();
    lines.chart           = ChartView::Lines;
    const auto menus      = ui::buildMenus(lines);

    ASSERT_FALSE(menus.empty());
    const auto id   = [](const ui::MenuItem& item) { return item.command.id; };
    const auto bars = std::ranges::find(menus[0].items, AppCommand::ShowBars, id);
    const auto line = std::ranges::find(menus[0].items, AppCommand::ShowLines, id);
    ASSERT_NE(bars, menus[0].items.end());
    ASSERT_NE(line, menus[0].items.end());
    EXPECT_TRUE(bars->separated);
    EXPECT_FALSE(bars->checked);
    EXPECT_TRUE(line->checked);
    const auto heat = std::ranges::find(menus[0].items, AppCommand::ShowHeatmap, id);
    ASSERT_NE(heat, menus[0].items.end());
    EXPECT_FALSE(heat->checked);
}
