// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/LayoutSolver.hpp"

#include "Sortly/Layout/Metrics.hpp"

#include <algorithm>

namespace Sortly::ui::layout {

std::vector<Rect> solveLayout(std::span<const PanelSpec> panels, const LayoutInput& input)
{
    std::vector<Rect> rects(panels.size());

    const float scale  = std::max(input.scale, 0.1f);
    const float gap    = kPanelGap * scale;
    const float margin = kContentMargin * scale;

    float topHeight = 0.0f;
    for (std::size_t i = 0; i < panels.size(); ++i)
    {
        if (panels[i].region != Region::Top)
            continue;

        rects[i] = { .x = 0.0f, .y = topHeight, .w = input.width, .h = panels[i].height * scale };
        topHeight += rects[i].h;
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

    return rects;
}

} // namespace Sortly::ui::layout
