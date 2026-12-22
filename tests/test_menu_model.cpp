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
    ASSERT_EQ(menus[0].items.size(), 3u);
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

    ASSERT_EQ(menus.size(), 2u);
    ASSERT_EQ(menus[0].items.size(), 2u);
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

TEST(MenuModelTest, CompactWindowsHaveNoPreviewOption)
{
    ui::MenuContext narrow = context();
    narrow.compact         = true;
    const auto menus       = ui::buildMenus(narrow);

    ASSERT_FALSE(menus.empty());
    for (const ui::MenuItem& item : menus[0].items)
        EXPECT_NE(item.command.id, AppCommand::TogglePreview);
}
