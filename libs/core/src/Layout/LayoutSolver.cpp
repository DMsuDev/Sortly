// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/LayoutSolver.hpp"

#include "Sortly/Layout/Metrics.hpp"

#include <algorithm>

namespace Sortly::ui::layout {

LayoutResult solveLayout(std::span<const PanelSpec> panels, const LayoutInput& input)
{
    LayoutResult result{ .panels = std::vector<Rect>(panels.size()) };
    std::vector<Rect>& rects = result.panels;

    const float scale = std::max(input.scale, 0.1f);
    result.compact = input.width / scale <= kCompactMaxWidth || input.height / scale < kCompactMaxHeight;

    const float margin = (result.compact ? kCompactMargin : kContentMargin) * scale;
    const float gap    = (result.compact ? kCompactMargin : kPanelGap) * scale;

    float top = 0.0f;
    for (std::size_t i = 0; i < panels.size(); ++i)
        if (panels[i].region == Region::Top)
        {
            rects[i] = { .x = 0.0f, .y = top, .w = input.width, .h = panels[i].size * scale };
            top += rects[i].h;
        }

    // The bottom panels span the window; the rail and the rest stand above them.
    float bottom = input.height - margin;
    for (std::size_t i = 0; i < panels.size(); ++i)
        if (panels[i].region == Region::Bottom)
        {
            const float height = panels[i].size * scale;
            rects[i] = { .x = margin, .y = bottom - height, .w = std::max(input.width - margin * 2.0f, 1.0f),
                         .h = height, };
            bottom -= height + gap;
        }

    const float height = std::max(bottom - top - margin, 1.0f);
    float       left   = margin;
    for (std::size_t i = 0; i < panels.size() && !result.compact; ++i)
        if (panels[i].region == Region::Rail)
        {
            rects[i] = { .x = left, .y = top + margin, .w = panels[i].size * scale, .h = height };
            left += rects[i].w + margin;
        }

    for (std::size_t i = 0; i < panels.size() && !result.compact && input.sidebar; ++i)
        if (panels[i].region == Region::Left)
        {
            rects[i] = { .x = left, .y = top + margin, .w = panels[i].size * scale, .h = height };
            left += rects[i].w + margin;
        }

    for (std::size_t i = 0; i < panels.size(); ++i)
        if (panels[i].region == Region::Fill)
            rects[i] = { .x = left, .y = top + margin, .w = std::max(input.width - left - margin, 1.0f), .h = height };

    return result;
}

bool cardsFitInPairs(float width, float scale)
{
    return width >= (kCardMinWidth * 2.0f + kCardGap) * std::max(scale, 0.1f);
}

std::size_t compactCardsPerRow(float width, std::size_t count, float scale)
{
    const float pair = (kCompactCardMinWidth * 2.0f + kCardGap) * std::max(scale, 0.1f);
    return count > 1 && width >= pair ? 2 : 1;
}

std::size_t figureColumns(float width, float scale)
{
    constexpr std::size_t kRow = 5; // One per metric.
    return width >= static_cast<float>(kRow) * kFigureMinWidth * scale ? kRow : 3;
}

} // namespace Sortly::ui::layout
