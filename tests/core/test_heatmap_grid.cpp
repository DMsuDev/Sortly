// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/HeatmapGrid.hpp"

#include <gtest/gtest.h>

using namespace Sortly;

TEST(HeatmapGridTest, HoldsEveryElementWithNoSpareRow)
{
    for (const std::size_t count : { 1uz, 16uz, 17uz, 64uz, 1000uz, 1024uz })
    {
        for (const float aspect : { 1.0f, 2.0f, 0.5f })
        {
            const HeatmapGrid grid = solveHeatmapGrid(count, 300.0f * aspect, 300.0f);
            EXPECT_GE(grid.columns * grid.rows, count) << count << " at " << aspect;
            EXPECT_LT(grid.columns * (grid.rows - 1), count) << count << " at " << aspect;
        }
    }
}

TEST(HeatmapGridTest, CellsStayNearlySquare)
{
    const HeatmapGrid grid = solveHeatmapGrid(1024, 600.0f, 300.0f);
    const float cell = (600.0f / static_cast<float>(grid.columns)) / (300.0f / static_cast<float>(grid.rows));
    EXPECT_GT(cell, 0.8f);
    EXPECT_LT(cell, 1.25f);
}

TEST(HeatmapGridTest, SurvivesAnEmptyArrayOrArea)
{
    const HeatmapGrid empty = solveHeatmapGrid(0, 100.0f, 100.0f);
    EXPECT_GE(empty.columns, 1u);
    EXPECT_GE(empty.rows, 1u);

    const HeatmapGrid flat = solveHeatmapGrid(10, 0.0f, 0.0f);
    EXPECT_GE(flat.columns * flat.rows, 10u);
}
