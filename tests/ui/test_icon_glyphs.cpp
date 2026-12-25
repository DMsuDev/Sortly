// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Icons.hpp"
#include "Sortly/Theme/IconGlyphs.hpp"

#include <gtest/gtest.h>
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <string>

namespace Sortly {
namespace {

std::string fontFile(const char* name)
{
    const auto root = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();
    return (root / "assets" / "fonts" / name).string();
}

struct Middle
{
    float x = 0.0f;
    float y = 0.0f;
};

/// Where the middle of what is actually painted falls. Some glyphs of lucide.ttf declare a
/// box taller than their drawing, so the box says nothing about what is seen.
Middle inkMiddle(const ImFontGlyph& glyph, const unsigned char* pixels, int width, int height)
{
    const int left   = static_cast<int>(std::lround(glyph.U0 * static_cast<float>(width)));
    const int right  = static_cast<int>(std::lround(glyph.U1 * static_cast<float>(width)));
    const int top    = static_cast<int>(std::lround(glyph.V0 * static_cast<float>(height)));
    const int bottom = static_cast<int>(std::lround(glyph.V1 * static_cast<float>(height)));

    int minX = right;
    int maxX = left;
    int minY = bottom;
    int maxY = top;
    for (int y = top; y < bottom; ++y)
        for (int x = left; x < right; ++x)
            if (pixels[y * width + x] > 32)
            {
                minX = std::min(minX, x);
                maxX = std::max(maxX, x + 1);
                minY = std::min(minY, y);
                maxY = std::max(maxY, y + 1);
            }

    const float scaleX = (glyph.X1 - glyph.X0) / static_cast<float>(right - left);
    const float scaleY = (glyph.Y1 - glyph.Y0) / static_cast<float>(bottom - top);
    return { .x = glyph.X0 + static_cast<float>(minX + maxX - left * 2) * 0.5f * scaleX,
             .y = glyph.Y0 + static_cast<float>(minY + maxY - top * 2) * 0.5f * scaleY, };
}

// The same merge FontManager does, with the real fonts: the offsets depend on their metrics.
TEST(IconGlyphsTest, EveryIconSitsInTheMiddleOfItsSlot)
{
    ImGuiContext* context = ImGui::CreateContext();
    ImFontAtlas&  atlas   = *ImGui::GetIO().Fonts;

    ImVector<ImWchar> ranges;
    for (const std::uint16_t codepoint : ui::kIconCodepoints)
    {
        ranges.push_back(codepoint);
        ranges.push_back(codepoint);
    }
    ranges.push_back(0);

    for (const float size : { 12.5f, 17.0f, 21.25f, 25.5f })
    {
        atlas.Clear();
        ImFont* font = atlas.AddFontFromFileTTF(fontFile("Inter-Regular.ttf").c_str(), size);
        ASSERT_NE(font, nullptr);
        ImFontConfig merge;
        merge.MergeMode        = true;
        merge.PixelSnapH       = true;
        merge.GlyphMinAdvanceX = size;
        ASSERT_NE(atlas.AddFontFromFileTTF(fontFile("lucide.ttf").c_str(), size, &merge, ranges.Data), nullptr);
        unsigned char* pixels = nullptr;
        int            width  = 0;
        int            height = 0;
        atlas.GetTexDataAsAlpha8(&pixels, &width, &height); // Builds it too.

        ui::centerIconGlyphs(*font, ui::kIconCodepoints);

        const ImFontGlyph* capital = font->FindGlyphNoFallback('H');
        ASSERT_NE(capital, nullptr);
        const float middle = (capital->Y0 + capital->Y1) * 0.5f;

        for (const std::uint16_t codepoint : ui::kIconCodepoints)
        {
            const ImFontGlyph* icon = font->FindGlyphNoFallback(codepoint);
            ASSERT_NE(icon, nullptr) << std::hex << codepoint;
            const Middle ink = inkMiddle(*icon, pixels, width, height);
            EXPECT_NEAR(ink.x, icon->AdvanceX * 0.5f, 1.0f) << std::hex << codepoint << ' ' << size;
            EXPECT_NEAR(ink.y, middle, 1.0f) << std::hex << codepoint << ' ' << size;
        }
    }

    ImGui::DestroyContext(context);
}

} // namespace
} // namespace Sortly
