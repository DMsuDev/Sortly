// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/ChartControls.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/UiKit.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>

namespace Sortly::ui {

float chartControlsWidth() { return compactButtonHeight(); }

void drawChartControls(ChartSettings& chart)
{
    constexpr const char* kPopupId = "##ChartOptions";
    const float side = chartControlsWidth();

    // The button is as narrow as its icon: any horizontal padding would push it off center.
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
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

    if (toggleSwitch("##NoGap", "No gap", !chart.barGap))
        chart.barGap = !chart.barGap;

    ImGui::EndPopup();
}

} // namespace Sortly::ui
