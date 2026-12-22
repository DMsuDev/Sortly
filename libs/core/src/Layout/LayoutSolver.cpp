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
    const float margin = std::max(kContentMargin, input.edgeInset) * scale;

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

    const auto stacked = [&](const PanelSpec& panel) {
        return (panel.region == Region::Left || panel.region == Region::Right) &&
               input.width / scale <= panel.stackBelow;
    };
    const auto stackedHeight = [&](const PanelSpec& panel) {
        return std::min(panel.height * scale, height * kMaxStackedShare);
    };

    // The height the stacked panels take decides how tall the columns are.
    float rowHeight = height;
    for (const PanelSpec& panel : panels)
        if (stacked(panel))
            rowHeight -= stackedHeight(panel) + gap;
    rowHeight = std::max(rowHeight, 1.0f);

    float stackedY = top + rowHeight + gap;
    float left     = margin;
    float right    = margin + width;
    for (std::size_t i = 0; i < panels.size(); ++i)
    {
        const PanelSpec& panel = panels[i];
        const float      w     = panel.width * scale;

        if (stacked(panel))
        {
            rects[i] = { .x = margin, .y = stackedY, .w = width, .h = stackedHeight(panel) };
            stackedY += rects[i].h + gap;
        }
        else if (panel.region == Region::Left)
        {
            rects[i] = { .x = left, .y = top, .w = w, .h = rowHeight };
            left += w + gap;
        }
        else if (panel.region == Region::Right)
        {
            right -= w;
            rects[i] = { .x = right, .y = top, .w = w, .h = rowHeight };
            right -= gap;
        }
    }

    for (std::size_t i = 0; i < panels.size(); ++i)
        if (panels[i].region == Region::Fill)
            rects[i] = { .x = left, .y = top, .w = std::max(right - left, 1.0f), .h = rowHeight };

    return rects;
}

} // namespace Sortly::ui::layout
