// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/DockLayout.hpp"

#include <gtest/gtest.h>

using namespace Sortly::ui::layout;

namespace {

constexpr DockWidths kWidths{ .full = 600.0f, .folded = 300.0f };

} // namespace

TEST(DockLayoutTest, ExactlyEnoughRoomStaysInOneRow)
{
    EXPECT_EQ(dockMode(760.0f, kWidths, kDockBarMinWidth), DockMode::Full);
    EXPECT_EQ(dockMode(460.0f, kWidths, kDockBarMinWidth), DockMode::Folded);
}

TEST(DockLayoutTest, FoldsWhenTheBarWouldBeTooShort)
{
    EXPECT_EQ(dockMode(759.0f, kWidths, kDockBarMinWidth), DockMode::Folded);
}

TEST(DockLayoutTest, UsesTwoRowsWhenEvenFoldedItDoesNotFit)
{
    EXPECT_EQ(dockMode(459.0f, kWidths, kDockBarMinWidth), DockMode::TwoRows);
}
