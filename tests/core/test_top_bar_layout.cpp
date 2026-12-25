// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/TopBarLayout.hpp"

#include <gtest/gtest.h>

using namespace Sortly::ui::layout;

namespace {

constexpr TopBarWidths kWidths{ .viewNames = 300.0f, .viewIcons = 120.0f,
                                .fullscreenName = 130.0f, .fullscreenIcon = 40.0f, };
constexpr float kGap = 8.0f;

} // namespace

TEST(TopBarLayoutTest, ARoomyBarNamesEverything)
{
    const TopBarFit fit = fitTopBar(438.0f, kWidths, kGap);
    EXPECT_TRUE(fit.viewNames);
    EXPECT_EQ(fit.fullscreen, FullscreenButton::Named);
}

TEST(TopBarLayoutTest, TheFullscreenNameGoesFirst)
{
    const TopBarFit fit = fitTopBar(437.0f, kWidths, kGap);
    EXPECT_TRUE(fit.viewNames);
    EXPECT_EQ(fit.fullscreen, FullscreenButton::Icon);
}

TEST(TopBarLayoutTest, ThenTheViewNames)
{
    const TopBarFit fit = fitTopBar(347.0f, kWidths, kGap);
    EXPECT_FALSE(fit.viewNames);
    EXPECT_EQ(fit.fullscreen, FullscreenButton::Icon);
}

TEST(TopBarLayoutTest, TheFullscreenButtonIsTheLastToLeave)
{
    EXPECT_EQ(fitTopBar(168.0f, kWidths, kGap).fullscreen, FullscreenButton::Icon);
    EXPECT_EQ(fitTopBar(167.0f, kWidths, kGap).fullscreen, FullscreenButton::Hidden);
}

TEST(TopBarLayoutTest, WithoutFullscreenOnlyTheViewNamesGiveWay)
{
    constexpr TopBarWidths widths{ .viewNames = 300.0f, .viewIcons = 120.0f };
    EXPECT_TRUE(fitTopBar(300.0f, widths, kGap).viewNames);
    EXPECT_FALSE(fitTopBar(299.0f, widths, kGap).viewNames);
    EXPECT_EQ(fitTopBar(900.0f, widths, kGap).fullscreen, FullscreenButton::Hidden);
}
