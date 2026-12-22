// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/LayoutSolver.hpp"

#include "Sortly/Layout/Metrics.hpp"

#include <algorithm>

namespace Sortly::ui::layout {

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

        const float barHeight = result.compact && panel.compactHeight > 0.0f ? panel.compactHeight : panel.height;
        rects[i] = { .x = 0.0f, .y = topHeight, .w = input.width, .h = barHeight * scale };
        topHeight += rects[i].h;
    }

    // Compact: every other panel takes the same place, and the tab bar picks which one is there.
    if (result.compact)
    {
        const float edge    = kCompactMargin * scale;
        const float width   = std::max(input.width - edge * 2.0f, 1.0f);
        const float barTop  = input.height - edge - kTabBarHeight * scale;
        const float top     = topHeight + edge;
        const Rect  content = { .x = edge, .y = top, .w = width, .h = std::max(barTop - edge - top, 1.0f) };

        result.tabBar = { .x = edge, .y = barTop, .w = width, .h = kTabBarHeight * scale };

        const auto tabs  = static_cast<std::size_t>(std::ranges::count_if(
            panels, [](const PanelSpec& panel) { return panel.region != Region::Top; }));
        const auto shown = input.tab < tabs ? input.tab : 0;

        std::size_t tab = 0;
        for (std::size_t i = 0; i < panels.size(); ++i)
            if (panels[i].region != Region::Top && tab++ == shown)
                rects[i] = content;

        return result;
    }

    const float top    = topHeight > 0.0f ? topHeight + gap : margin;
    const float width  = std::max(input.width - margin * 2.0f, 1.0f);
    const float height = std::max(input.height - top - margin, 1.0f);

    const auto column = [](const PanelSpec& panel) {
        return panel.region == Region::Left || panel.region == Region::Right;
    };
    const auto hidden  = [&](const PanelSpec& panel) { return input.preview && column(panel); };
    const auto stacked = [&](const PanelSpec& panel) {
        return column(panel) && !hidden(panel) && input.width / scale <= panel.stackBelow;
    };
    const auto stackedHeight = [&](const PanelSpec& panel) {
        return std::min(panel.height * scale, height * kMaxStackedShare);
    };

    // Columns keep the whole height. Stacked panels go under the Fill panel and take it from there.
    float left  = margin;
    float right = margin + width;
    for (std::size_t i = 0; i < panels.size(); ++i)
    {
        const PanelSpec& panel = panels[i];
        const float      w     = panel.width * scale;

        if (hidden(panel) || stacked(panel))
            continue;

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

    const float fillWidth = std::max(right - left, 1.0f);

    float fillHeight = height;
    for (const PanelSpec& panel : panels)
        if (stacked(panel))
            fillHeight -= stackedHeight(panel) + gap;
    fillHeight = std::max(fillHeight, 1.0f);

    float stackedY = top + fillHeight + gap;
    for (std::size_t i = 0; i < panels.size(); ++i)
    {
        if (stacked(panels[i]))
        {
            rects[i] = { .x = left, .y = stackedY, .w = fillWidth, .h = stackedHeight(panels[i]) };
            stackedY += rects[i].h + gap;
        }
        else if (panels[i].region == Region::Fill)
        {
            rects[i] = { .x = left, .y = top, .w = fillWidth, .h = fillHeight };
        }
    }

    return result;
}

} // namespace Sortly::ui::layout
