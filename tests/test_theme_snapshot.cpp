// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Theme/ThemeSnapshot.hpp"

#include <gtest/gtest.h>

#include <utility>

using namespace Sortly::ui;

namespace {

ThemeSnapshot snapshot(const ImVec4& ink, float pad, const ImVec2& spacing = {})
{
    return { .colors = { { "s", { { "ink", ink } } } },
             .styles = { { "s", { { "pad", pad }, { "spacing", spacing } } } }, };
}

ImVec4 inkOf(const ThemeSnapshot& values) { return values.colors.at("s").at("ink"); }
float  padOf(const ThemeSnapshot& values) { return std::get<float>(values.styles.at("s").at("pad")); }

const ImVec4 kBlack(0.0f, 0.0f, 0.0f, 1.0f);
const ImVec4 kWhite(1.0f, 1.0f, 1.0f, 1.0f);
const ImVec4 kAutomatic(0.0f, 0.0f, 0.0f, -1.0f);

} // namespace

TEST(ThemeSnapshotTest, MixBlendsColorsAndSizes)
{
    const auto half = mix(snapshot(kBlack, 10.0f, { 0.0f, 4.0f }), snapshot(kWhite, 20.0f, { 2.0f, 8.0f }), 0.5f);
    EXPECT_FLOAT_EQ(inkOf(half).x, 0.5f);
    EXPECT_FLOAT_EQ(padOf(half), 15.0f);
    EXPECT_FLOAT_EQ(std::get<ImVec2>(half.styles.at("s").at("spacing")).y, 6.0f);
}

TEST(ThemeSnapshotTest, MixDoesNotBlendAutomaticColors)
{
    for (const auto& [from, to] : { std::pair(kAutomatic, kWhite), std::pair(kWhite, kAutomatic) })
    {
        const auto half = mix(snapshot(from, 0.0f), snapshot(to, 0.0f), 0.5f);
        EXPECT_FLOAT_EQ(inkOf(half).x, to.x);
        EXPECT_FLOAT_EQ(inkOf(half).w, to.w);
    }
}

TEST(ThemeSnapshotTest, MixKeepsTargetValuesTheSourceLacks)
{
    const auto half = mix({}, snapshot(kWhite, 20.0f), 0.5f);
    EXPECT_FLOAT_EQ(inkOf(half).x, 1.0f);
    EXPECT_FLOAT_EQ(padOf(half), 20.0f);
}

TEST(ThemeTransitionTest, EasesTowardTheTargetAndStopsThere)
{
    ThemeTransition fade(snapshot(kBlack, 10.0f), snapshot(kWhite, 20.0f), 0.2f);
    EXPECT_FLOAT_EQ(padOf(fade.advance(0.05f)), 11.5625f); // smoothstep(0.25) = 0.15625
    EXPECT_FALSE(fade.done());
    EXPECT_FLOAT_EQ(padOf(fade.advance(1.0f)), 20.0f);
    EXPECT_TRUE(fade.done());
}
