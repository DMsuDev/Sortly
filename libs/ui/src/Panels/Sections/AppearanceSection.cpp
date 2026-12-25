// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sections.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Overlay.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/ThemeManager.hpp"
#include "Sortly/Theme/UiTheme.hpp"
#include "Sortly/Animation/ChartElements.hpp"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <string>

namespace Sortly::sections {

namespace {

// Design pixels.
constexpr float kFactorGap = 2.0f;

void caption(const char* text)
{
    const ui::ScopedFont font(ui::fonts::Label);
    ImGui::Spacing();
    ImGui::TextColored(ui::palette::getColor(ui::palette::Color::Muted), "%s", text);
}

void drawTheme(UiState& state, float height)
{
    caption("Theme");
    const std::string& current = ui::ThemeManager::getCurrentThemeName();
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(ImGui::GetStyle().FramePadding.x, (height - ImGui::GetFontSize()) * 0.5f));
    const bool choosing = ImGui::BeginCombo("##Theme", current.c_str());
    ImGui::PopStyleVar();
    if (choosing)
    {
        for (const std::string& name : ui::ThemeManager::getThemeNames())
            if (ImGui::Selectable(name.c_str(), name == current))
                state.post(AppCommand::ApplyTheme, name);
        ImGui::EndCombo();
    }

    if (ui::iconButton(ICON_IMPORT "  Import theme...", ImVec2(-1.0f, height), ui::ButtonKind::Secondary, ui::fonts::Body))
        state.post(AppCommand::ImportTheme);
}

// How strong the halos and background lights are. Not part of the theme.
void drawGlow(GlowLevel& glow, float height)
{
    constexpr std::array kNames{ "Subtle", "Medium", "Intense" };
    const float gap   = ui::scaled(kFactorGap);
    const float width = (ImGui::GetContentRegionAvail().x - gap * static_cast<float>(kNames.size() - 1))
                        / static_cast<float>(kNames.size());

    caption("Glow");
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
    for (std::size_t i = 0; i < kNames.size(); ++i)
    {
        const auto level = static_cast<GlowLevel>(i);
        if (i > 0)
            ImGui::SameLine(0.0f, gap);
        if (ui::iconButton(kNames[i], ImVec2(width, height),
                           glow == level ? ui::ButtonKind::Primary : ui::ButtonKind::Secondary, ui::fonts::Body))
            glow = level;
    }
    ImGui::PopStyleVar();
}

// One button per factor. The one in use is filled, which may be below the chosen one on a small array.
void drawDetail(ChartSettings& chart, int elementCount, float height)
{
    const auto  count = static_cast<std::size_t>(std::max(elementCount, 0));
    const int   inUse = effectiveDownsample(chart.downsample, count);
    const float gap   = ui::scaled(kFactorGap);
    const float width = (ImGui::GetContentRegionAvail().x - gap * static_cast<float>(kDownsampleFactors.size() - 1))
                        / static_cast<float>(kDownsampleFactors.size());

    caption("Chart detail");
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f)); // Centers the factor in its button.
    for (std::size_t i = 0; i < kDownsampleFactors.size(); ++i)
    {
        const int  factor    = kDownsampleFactors[i];
        const bool available = effectiveDownsample(factor, count) == factor;
        if (i > 0)
            ImGui::SameLine(0.0f, gap);

        const std::string label = std::format("x{}", factor);
        ImGui::BeginDisabled(!available);
        if (ui::iconButton(label.c_str(), ImVec2(width, height),
                           factor == inUse ? ui::ButtonKind::Primary : ui::ButtonKind::Secondary, ui::fonts::Body))
            chart.downsample = factor;
        ImGui::EndDisabled();

        if (!available && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ui::setTooltip("Fewer than %d elements would be drawn.", kMinDrawnElements);
    }
    ImGui::PopStyleVar();
    ImGui::Spacing();
}

} // namespace

void appearance(UiContext& ctx)
{
    ChartSettings& chart  = ctx.settings.chart;
    const float    height = ui::controlHeight(ctx.compact);

    drawTheme(ctx.state, height);
    drawGlow(ctx.settings.glow, height);
    drawDetail(chart, ctx.settings.elementCount, height);

    const ImVec2 row(ImGui::GetContentRegionAvail().x, height);
    if (chart.view == ChartView::Lines)
    {
        if (ui::toggleSwitch("##FilledLines", "Filled lines", chart.filledLines, row))
            chart.filledLines = !chart.filledLines;
    }
    else if (ui::toggleSwitch("##Gap", "No gap", !chart.gap, row))
    {
        chart.gap = !chart.gap;
    }

    if (ui::toggleSwitch("##Smooth", "Smooth animations", ctx.settings.smoothMotion, row))
        ctx.state.post(AppCommand::ToggleSmoothMotion);
}

} // namespace Sortly::sections
