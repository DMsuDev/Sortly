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

constexpr std::array<ViewChoice, 2> kViews = { {
    { .view = ChartView::Bars, .named = ICON_CHART "  Bars", .icon = ICON_CHART, .tooltip = "Bars view" },
    { .view = ChartView::Lines, .named = ICON_CHART_LINE "  Lines", .icon = ICON_CHART_LINE, .tooltip = "Lines view" },
}, };

// Design pixels.
constexpr float kNamePadding  = 10.0f; // On each side of a named segment.
constexpr float kSegmentGap   = 2.0f;
constexpr float kOptionsGap   = 8.0f;  // Between the selector and the options button.
constexpr float kTrackPadding = 3.0f;

// Every segment is as wide as the longest name.
[[nodiscard]] float segmentWidth(bool labelled)
{
    float width = compactButtonHeight();
    if (!labelled)
        return width;

    const ScopedFont font(fonts::Body);
    for (const ViewChoice& choice : kViews)
        width = std::max(width, ImGui::CalcTextSize(choice.named).x + scaled(kNamePadding) * 2.0f);
    return width;
}

[[nodiscard]] float selectorWidth(bool labelled)
{
    const auto count = static_cast<float>(kViews.size());
    return segmentWidth(labelled) * count + scaled(kSegmentGap) * (count - 1.0f);
}

void drawViewSelector(ChartSettings& chart, bool labelled)
{
    const ImVec2 size(segmentWidth(labelled), compactButtonHeight());
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float  track  = scaled(kTrackPadding);
    ImGui::GetWindowDrawList()->AddRectFilled(
        ImVec2(origin.x - track, origin.y - track),
        ImVec2(origin.x + selectorWidth(labelled) + track, origin.y + size.y + track),
        palette::getColorU32(palette::Color::Track), ImGui::GetStyle().FrameRounding + track);

    for (std::size_t i = 0; i < kViews.size(); ++i)
    {
        const ViewChoice& choice = kViews[i];
        const bool        active = chart.view == choice.view;
        // Placed by hand: SameLine would drop them to the line's own top, wherever the first one is.
        ImGui::SetCursorScreenPos(ImVec2(origin.x + static_cast<float>(i) * (size.x + scaled(kSegmentGap)), origin.y));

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
    }
}

} // namespace

float chartControlsWidth(bool labelled)
{
    return selectorWidth(labelled) + scaled(kOptionsGap) + compactButtonHeight();
}

void drawChartControls(ChartSettings& chart, bool labelled)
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
    ImGui::EndPopup();
}

} // namespace Sortly::ui
