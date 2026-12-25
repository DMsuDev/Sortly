// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Theme/IconGlyphs.hpp"

#include <algorithm>
#include <cmath>

namespace Sortly::ui {

namespace {

/// The middle of what is painted, in the units of the glyph's quad.
ImVec2 inkMiddle(const ImFontGlyph& glyph, const unsigned char* pixels, int width, int height)
{
    constexpr unsigned char kFaint = 32; // Below this, antialiasing does not show.

    const int left   = static_cast<int>(std::round(glyph.U0 * static_cast<float>(width)));
    const int right  = static_cast<int>(std::round(glyph.U1 * static_cast<float>(width)));
    const int top    = static_cast<int>(std::round(glyph.V0 * static_cast<float>(height)));
    const int bottom = static_cast<int>(std::round(glyph.V1 * static_cast<float>(height)));

    int minX = right;
    int maxX = left;
    int minY = bottom;
    int maxY = top;
    for (int y = top; y < bottom; ++y)
        for (int x = left; x < right; ++x)
            if (pixels[y * width + x] > kFaint)
            {
                minX = std::min(minX, x);
                maxX = std::max(maxX, x + 1);
                minY = std::min(minY, y);
                maxY = std::max(maxY, y + 1);
            }
    if (minX >= maxX) // Nothing painted: the quad is all there is.
        return { (glyph.X0 + glyph.X1) * 0.5f, (glyph.Y0 + glyph.Y1) * 0.5f };

    const float scaleX = (glyph.X1 - glyph.X0) / static_cast<float>(right - left);
    const float scaleY = (glyph.Y1 - glyph.Y0) / static_cast<float>(bottom - top);
    return { glyph.X0 + static_cast<float>(minX + maxX - left * 2) * 0.5f * scaleX,
             glyph.Y0 + static_cast<float>(minY + maxY - top * 2) * 0.5f * scaleY };
}

} // namespace

// lucide.ttf crops every glyph to its shape and puts it on the bottom-left corner of the em,
// and some (minus, x) declare a box taller than the drawing. So each one moves on its own,
// by what is painted.
void centerIconGlyphs(ImFont& font, std::span<const std::uint16_t> codepoints)
{
    unsigned char* pixels = nullptr;
    int            width  = 0;
    int            height = 0;
    font.ContainerAtlas->GetTexDataAsAlpha8(&pixels, &width, &height);

    const ImFontGlyph* capital = font.FindGlyphNoFallback('H');
    const float        middle  = capital ? (capital->Y0 + capital->Y1) * 0.5f : font.FontSize * 0.5f;

    for (const std::uint16_t codepoint : codepoints)
    {
        const ImFontGlyph* found = font.FindGlyphNoFallback(codepoint);
        if (!found)
            continue;

        ImFontGlyph& glyph = font.Glyphs[static_cast<int>(found - font.Glyphs.Data)];
        const ImVec2 ink   = inkMiddle(glyph, pixels, width, height);
        // Whole pixels, so the icon stays as sharp as it was rasterized.
        const float dx = std::round(glyph.AdvanceX * 0.5f - ink.x);
        const float dy = std::round(middle - ink.y);
        glyph.X0 += dx;
        glyph.X1 += dx;
        glyph.Y0 += dy;
        glyph.Y1 += dy;
    }
}

} // namespace Sortly::ui
