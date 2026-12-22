// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Menu/MenuModel.hpp"

#include <gtest/gtest.h>

#include <string>
#include <vector>

using namespace Sortly;

namespace {

ui::MenuContext context()
{
    return { .canFullscreen = true, .smoothMotion = true, .currentTheme = "Light", .themes = { "Dark", "Light" } };
}

} // namespace

TEST(MenuModelTest, ListsViewThenThemes)
{
    const auto menus = ui::buildMenus(context());

    ASSERT_EQ(menus.size(), 2u);
    EXPECT_STREQ(menus[0].label, "View");
    EXPECT_STREQ(menus[1].label, "Themes");
}

TEST(MenuModelTest, OffersEveryThemeAndChecksTheCurrentOne)
{
    const auto menus = ui::buildMenus(context());

    ASSERT_EQ(menus.size(), 2u);
    const auto& themes = menus[1].items;
    ASSERT_EQ(themes.size(), 2u);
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

    ASSERT_EQ(menus.size(), 2u);
    ASSERT_EQ(menus[0].items.size(), 2u);
    EXPECT_EQ(menus[0].items[0].command.id, AppCommand::ToggleFullscreen);
    EXPECT_TRUE(menus[0].items[0].checked);
    EXPECT_EQ(menus[0].items[1].command.id, AppCommand::ToggleSmoothMotion);
    EXPECT_FALSE(menus[0].items[1].checked);
}

TEST(MenuModelTest, HidesFullscreenWhereTheAppCannotToggleIt)
{
    ui::MenuContext web = context();
    web.canFullscreen   = false;

    const auto menus = ui::buildMenus(web);

    ASSERT_EQ(menus.size(), 2u);
    ASSERT_EQ(menus[0].items.size(), 1u);
    EXPECT_EQ(menus[0].items[0].command.id, AppCommand::ToggleSmoothMotion);
}
