// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/ChartControls.hpp"

#include "Sortly/Animation/ChartElements.hpp"
#include "Sortly/Icons.hpp"
#include "Sortly/Kit/UiKit.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <format>
#include <string>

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
constexpr float kOptionsGap   = 8.0f;  // Between the selector and the options button.
constexpr float kTrackPadding = 3.0f;

// Each segment takes what its own name needs: at the width of the longest one, the names would not
// fit beside the title in the default window.
[[nodiscard]] float segmentWidth(const ViewChoice& choice, bool labelled)
{
    if (!labelled)
        return compactButtonHeight();

    const ScopedFont font(fonts::Body);
    return std::max(compactButtonHeight(), ImGui::CalcTextSize(choice.named).x + scaled(kNamePadding) * 2.0f);
}

[[nodiscard]] float selectorWidth(bool labelled)
{
    float width = -scaled(kSegmentGap);
    for (const ViewChoice& choice : kViews)
        width += segmentWidth(choice, labelled) + scaled(kSegmentGap);
    return width;
}

void drawViewSelector(ChartSettings& chart, bool labelled)
{
    const float  height = compactButtonHeight();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float  track  = scaled(kTrackPadding);
    ImGui::GetWindowDrawList()->AddRectFilled(
        ImVec2(origin.x - track, origin.y - track),
        ImVec2(origin.x + selectorWidth(labelled) + track, origin.y + height + track),
        palette::getColorU32(palette::Color::Track), ImGui::GetStyle().FrameRounding + track);

    float x = origin.x;
    for (std::size_t i = 0; i < kViews.size(); ++i)
    {
        const ViewChoice& choice = kViews[i];
        const bool        active = chart.view == choice.view;
        const ImVec2      size(segmentWidth(choice, labelled), height);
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
}

void drawViewOptions(ChartSettings& chart)
{
    switch (chart.view)
    {
        case ChartView::Bars:
            if (toggleSwitch("##NoGap", "No gap", !chart.barGap))
                chart.barGap = !chart.barGap;
            break;
        case ChartView::Lines:
            if (toggleSwitch("##FilledLines", "Filled lines", chart.filledLines))
                chart.filledLines = !chart.filledLines;
            break;
        case ChartView::Heatmap:
            if (toggleSwitch("##HeatmapNoGap", "No gap", !chart.heatmapGap))
                chart.heatmapGap = !chart.heatmapGap;
            break;
    }
}

// One button per factor. The one in use is filled, which may be below the chosen one on a small array.
void drawDownsample(ChartSettings& chart, int elementCount)
{
    const auto  count = static_cast<std::size_t>(std::max(elementCount, 0));
    const int   inUse = effectiveDownsample(chart.downsample, count);
    const ImVec2 size(compactButtonHeight() * 1.3f, compactButtonHeight());

    ImGui::Separator();
    ImGui::TextDisabled("Downsample");
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f)); // Centers the factor in its button.
    for (std::size_t i = 0; i < kDownsampleFactors.size(); ++i)
    {
        const int  factor    = kDownsampleFactors[i];
        const bool available = effectiveDownsample(factor, count) == factor;
        if (i > 0)
            ImGui::SameLine(0.0f, scaled(kSegmentGap));

        const std::string label = std::format("x{}", factor);
        ImGui::BeginDisabled(!available);
        if (iconButton(label.c_str(), size, factor == inUse ? ButtonKind::Primary : ButtonKind::Secondary, fonts::Body))
            chart.downsample = factor;
        ImGui::EndDisabled();

        if (!available && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            setTooltip("Fewer than %d elements would be drawn.", kMinDrawnElements);
    }
    ImGui::PopStyleVar();
}

} // namespace

float chartControlsWidth(bool labelled)
{
    return selectorWidth(labelled) + scaled(kOptionsGap) + compactButtonHeight();
}

void drawChartControls(ChartSettings& chart, int elementCount, bool labelled)
{
    constexpr const char* kPopupId = "##ChartOptions";
    const float  side   = compactButtonHeight();
    const ImVec2 origin = ImGui::GetCursorScreenPos();

    // The options button is as narrow as its icon: any horizontal padding would push it off center.
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
    drawViewSelector(chart, labelled);
    ImGui::SetCursorScreenPos(ImVec2(origin.x + chartControlsWidth(labelled) - side, origin.y));
    const bool clicked = iconButton(ICON_SLIDERS "##ChartOptionsButton", ImVec2(side, side), ButtonKind::Secondary, fonts::Body);
    ImGui::PopStyleVar();

    if (clicked)
        ImGui::OpenPopup(kPopupId);
    if (ImGui::IsItemHovered())
        setTooltip("%s", "Chart options");

    // Hangs from the right edge of the button, so it stays inside the window.
    ImGui::SetNextWindowPos(ImVec2(ImGui::GetItemRectMax().x, ImGui::GetItemRectMax().y + scaled(6.0f)),
                            ImGuiCond_Appearing, ImVec2(1.0f, 0.0f));
    if (!beginPopup(kPopupId))
        return;

    drawViewOptions(chart);
    drawDownsample(chart, elementCount);
    ImGui::EndPopup();
}

} // namespace Sortly::ui
