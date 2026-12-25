// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/ChartControls.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/UiKit.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>

#include <algorithm>
#include <array>

namespace Sortly::ui {

namespace {

struct ViewChoice
{
    ChartView   view;
    const char* named;
    const char* icon;
    const char* tooltip;
};

constexpr std::array<ViewChoice, 3> kViews = { {
    { .view = ChartView::Bars, .named = ICON_CHART "  Bars", .icon = ICON_CHART, .tooltip = "Bars view" },
    { .view = ChartView::Lines, .named = ICON_CHART_LINE "  Lines", .icon = ICON_CHART_LINE, .tooltip = "Lines view" },
    { .view = ChartView::Heatmap, .named = ICON_GRID_3X3 "  Heatmap", .icon = ICON_GRID_3X3, .tooltip = "Heatmap view" },
}, };

// Design pixels.
constexpr float kNamePadding  = 10.0f; // On each side of a named segment.
constexpr float kSegmentGap   = 2.0f;
constexpr float kTrackPadding = 3.0f;

// Each segment takes what its own name needs: at the width of the longest one, the names would not
// fit beside the title in the default window.
[[nodiscard]] float segmentWidth(const ViewChoice& choice, bool labelled, float height)
{
    if (!labelled)
        return height;

    const ScopedFont font(fonts::Body);
    return std::max(height, ImGui::CalcTextSize(choice.named).x + scaled(kNamePadding) * 2.0f);
}

} // namespace

float viewSelectorWidth(bool labelled, float height)
{
    float width = -scaled(kSegmentGap);
    for (const ViewChoice& choice : kViews)
        width += segmentWidth(choice, labelled, height) + scaled(kSegmentGap);
    return width;
}

void drawViewSelector(ChartSettings& chart, bool labelled, float height)
{
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float  track  = scaled(kTrackPadding);
    ImGui::GetWindowDrawList()->AddRectFilled(
        ImVec2(origin.x - track, origin.y - track),
        ImVec2(origin.x + viewSelectorWidth(labelled, height) + track, origin.y + height + track),
        palette::getColorU32(palette::Color::Track), ImGui::GetStyle().FrameRounding + track);

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f)); // Centers each icon.
    float x = origin.x;
    for (std::size_t i = 0; i < kViews.size(); ++i)
    {
        const ViewChoice& choice = kViews[i];
        const bool        active = chart.view == choice.view;
        const ImVec2      size(segmentWidth(choice, labelled, height), height);
        // Placed by hand: SameLine would drop them to the line's own top, wherever the first one is.
        ImGui::SetCursorScreenPos(ImVec2(x, origin.y));
        x += size.x + scaled(kSegmentGap);

        ImGui::PushID(static_cast<int>(i));
        {
            const ScopedColor transparent(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f), !active);
            if (iconButton(labelled ? choice.named : choice.icon, size,
                           active ? ButtonKind::Primary : ButtonKind::Secondary, fonts::Body))
                chart.view = choice.view;
        }
        ImGui::PopID();

        if (!labelled && ImGui::IsItemHovered())
            setTooltip("%s", choice.tooltip);
    }
    ImGui::PopStyleVar();
}

} // namespace Sortly::ui
