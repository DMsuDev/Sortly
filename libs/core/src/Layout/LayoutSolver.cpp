// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/LayoutSolver.hpp"

#include "Sortly/Layout/Metrics.hpp"

#include <algorithm>
#include <cmath>

namespace Sortly::ui::layout {

namespace {

// Full width in a wide window, down to its minimum just before the window turns compact.
float columnWidth(const PanelSpec& panel, float windowWidth)
{
    if (panel.minWidth <= 0.0f)
        return panel.width;

    const float room = std::clamp((windowWidth - kCompactMaxWidth) / (kFullColumnsWidth - kCompactMaxWidth), 0.0f, 1.0f);
    return std::lerp(panel.minWidth, panel.width, room);
}

} // namespace

LayoutResult solveLayout(std::span<const PanelSpec> panels, const LayoutInput& input)
{
    LayoutResult result{ .panels = std::vector<Rect>(panels.size()), .tabBar = {} };
    std::vector<Rect>& rects = result.panels;

    const float scale  = std::max(input.scale, 0.1f);
    const float gap    = kPanelGap * scale;
    const float margin = kContentMargin * scale;

    result.compact = input.width / scale <= kCompactMaxWidth || input.height / scale < kCompactMaxHeight;

    float topHeight = 0.0f;
    for (std::size_t i = 0; i < panels.size(); ++i)
    {
        const PanelSpec& panel = panels[i];
        if (panel.region != Region::Top)
            continue;

        const float barHeight = (result.compact || input.preview) && panel.compactHeight > 0.0f ? panel.compactHeight : panel.height;
        rects[i] = { .x = 0.0f, .y = topHeight, .w = input.width, .h = barHeight * scale };
        topHeight += rects[i].h;
    }

    // Compact or preview: one panel takes everything under the bar. Preview shows the Fill panel;
    // a compact window lets the tab bar pick.
    if (result.compact || input.preview)
    {
        const float edge   = kCompactMargin * scale;
        const float width  = std::max(input.width - edge * 2.0f, 1.0f);
        const float tabs   = input.preview ? 0.0f : kTabBarHeight * scale + edge;
        const float top    = topHeight + edge;
        const Rect content = { .x = edge, .y = top, .w = width, .h = std::max(input.height - top - edge - tabs, 1.0f) };

        if (input.preview)
        {
            for (std::size_t i = 0; i < panels.size(); ++i)
                if (panels[i].region == Region::Fill)
                    rects[i] = content;
            return result;
        }

        result.tabBar = { .x = edge, .y = input.height - edge - kTabBarHeight * scale, .w = width,
                          .h = kTabBarHeight * scale, };

        const auto count = static_cast<std::size_t>(std::ranges::count_if(
            panels, [](const PanelSpec& panel) { return panel.region != Region::Top; }));
        const auto shown = input.tab < count ? input.tab : 0;

        std::size_t tab = 0;
        for (std::size_t i = 0; i < panels.size(); ++i)
            if (panels[i].region != Region::Top && tab++ == shown)
                rects[i] = content;

        return result;
    }

    const float top    = topHeight > 0.0f ? topHeight + gap : margin;
    const float width  = std::max(input.width - margin * 2.0f, 1.0f);
    const float height = std::max(input.height - top - margin, 1.0f);

    float left  = margin;
    float right = margin + width;
    for (std::size_t i = 0; i < panels.size(); ++i)
    {
        const PanelSpec& panel = panels[i];
        const float      w     = columnWidth(panel, input.width / scale) * scale;

        if (panel.region == Region::Left)
        {
            rects[i] = { .x = left, .y = top, .w = w, .h = height };
            left += w + gap;
        }
        else if (panel.region == Region::Right)
        {
            right -= w;
            rects[i] = { .x = right, .y = top, .w = w, .h = height };
            right -= gap;
        }
    }

    for (std::size_t i = 0; i < panels.size(); ++i)
        if (panels[i].region == Region::Fill)
            rects[i] = { .x = left, .y = top, .w = std::max(right - left, 1.0f), .h = height };

    return result;
}

bool cardsFitInPairs(float width, float scale)
{
    return width >= (kCardMinWidth * 2.0f + kCardGap) * std::max(scale, 0.1f);
}

float packingToFit(float fullHeight, float room, float savings)
{
    return savings > 0.0f ? std::clamp((fullHeight - room) / savings, 0.0f, 1.0f) : 0.0f;
}

std::size_t compactCardsPerRow(float width, std::size_t count, float scale)
{
    const float pair = (kCompactCardMinWidth * 2.0f + kCardGap) * std::max(scale, 0.1f);
    return count > 1 && width >= pair ? 2 : 1;
}

} // namespace Sortly::ui::layout
