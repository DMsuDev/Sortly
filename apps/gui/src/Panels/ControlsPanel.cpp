// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "ControlsPanel.hpp"
#include "Sortly/Gui/Scaling.hpp"
#include "Sortly/Gui/Theme/Palette.hpp"
#include "Sortly/Gui/Icons.hpp"
#include "Sortly/Gui/Theme/UiTheme.hpp"
#include "Sortly/Gui/Widgets/PlaybackBar.hpp"
#include "Sortly/Gui/Widgets/UiKit.hpp"

#include <sortrace/algorithms/registry.hpp>

#include <imgui.h>

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <format>
#include <string>

namespace Sortly {

namespace {

void sectionSeparator()
{
    ImGui::Dummy(ImVec2(0.0f, ui::scaled(4.0f)));
    ImGui::Separator();
    ImGui::Dummy(ImVec2(0.0f, ui::scaled(4.0f)));
}

/// @return True if the selection changed.
bool drawAlgorithmList(RunSettings& settings)
{
    ui::sectionLabel(ICON_LIST, "ALGORITHMS");
    {
        const ui::ScopedFont font(ui::fonts::Label);
        ui::rightAlignedOnLine(std::format("{} / {} selected", settings.algorithms.size(), settings.capacity()),
                            settings.complete() ? ui::palette::getColor(ui::palette::Color::Muted) : ui::palette::getColor(ui::palette::Color::Warning));
    }
    ImGui::Spacing();

    bool changed = false;
    for (const auto& info : sortrace::algorithms())
    {
        const auto found = std::ranges::find(settings.algorithms, info.type);
        const bool selected = found != settings.algorithms.end();
        // With several slots, a full selection must be released before another algorithm can join.
        const bool locked = !selected && settings.algorithms.size() >= settings.capacity() && settings.capacity() > 1;

        int colorPushes = 0;
        if (selected)
        {
            const ImVec4 color = ui::palette::getSlotColor(static_cast<std::size_t>(found - settings.algorithms.begin()));
            ImGui::PushStyleColor(ImGuiCol_CheckMark, color);
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ui::palette::withAlpha(color, 0.22f));
            ImGui::PushStyleColor(ImGuiCol_Border, ui::palette::withAlpha(color, 0.7f));
            colorPushes = 3;
        }

        ImGui::BeginDisabled(locked);
        char label[128];
        const auto [out, _] = std::format_to_n(label, sizeof(label) - 1, "{}", info.meta.name);
        *out = '\0';

        bool checked = selected;
        if (ImGui::Checkbox(label, &checked))
            changed |= settings.toggle(info.type);
        ImGui::EndDisabled();

        if (colorPushes > 0)
            ImGui::PopStyleColor(colorPushes);
    }

    if (!settings.complete())
    {
        const std::size_t missing = settings.capacity() - settings.algorithms.size();
        ImGui::PushFont(ui::fonts::Label);
        ImGui::TextColored(ui::palette::getColor(ui::palette::Color::Warning), "Select %zu more to start.", missing);
        ImGui::PopFont();
    }
    return changed;
}

/// @return True if the dataset changed.
bool drawArraySettings(RunSettings& settings)
{
    ui::sectionLabel(ICON_SLIDERS, "ARRAY SETTINGS");
    ImGui::Spacing();

    bool changed = false;

    ImGui::TextUnformatted("Array size");
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::SliderInt("##Elements", &settings.elementCount,
                     RunSettings::kMinElements, RunSettings::kMaxElements, "%d values");
    // Rebuilding while the slider is dragged would restart every algorithm on each frame.
    if (ImGui::IsItemDeactivatedAfterEdit())
        changed = true;

    ImGui::Spacing();
    if (ui::iconButton(ICON_SHUFFLE "  New array", ImVec2(-1.0f, ui::compactButtonHeight()), ui::ButtonKind::Secondary, ui::fonts::Body))
    {
        settings.reshuffle();
        changed = true;
    }
    if (ImGui::IsItemHovered())
        ui::setTooltip("Every algorithm sorts the same data, and keeps it until you ask for a new array.");

    return changed;
}

void drawSpeed(RunSettings& settings)
{
    ui::sectionLabel(ICON_GAUGE, "ANIMATION SPEED");
    ImGui::Spacing();

    ImGui::SetNextItemWidth(-1.0f);
    ImGui::SliderFloat("##Speed", &settings.speed, RunSettings::kMinSpeed, RunSettings::kMaxSpeed, "%.2gx",
                       ImGuiSliderFlags_Logarithmic);

    ImGui::PushFont(ui::fonts::Label);
    ImGui::TextDisabled("Slow");
    ImGui::SameLine(ImGui::GetContentRegionMax().x - ImGui::CalcTextSize("Fast").x);
    ImGui::TextDisabled("Fast");
    ImGui::PopFont();
}

} // namespace

float ControlsPanel::width() const
{
    const float chrome = 2.0f * ui::scaled(16.0f) + 2.0f; // window padding + border
    return std::max(ui::scaled(252.0f), ui::minPlaybackWidth() + chrome);
}

void ControlsPanel::draw(UiContext& ctx)
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ui::scaled(16.0f, 14.0f));
    ImGui::BeginChild("Controls", ImVec2(ctx.width, 0.0f),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();

    // Compact metrics for everything in the sidebar: checkboxes, sliders and buttons.
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ui::scaled(8.0f, 4.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,  ui::scaled(8.0f, 6.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize,  ui::scaled(10.0f));

    RunSettings& settings = ctx.settings;
    bool changed = false;

    // The settings scroll; the playback controls stay pinned below them. The footer height is the
    // one measured on the previous frame, so the scrolling area never overlaps it.
    ImGui::BeginChild("##Settings", ImVec2(0.0f, -m_FooterHeight), ImGuiChildFlags_None);
    changed |= drawAlgorithmList(settings);
    sectionSeparator();
    changed |= drawArraySettings(settings);
    sectionSeparator();
    drawSpeed(settings);
    ImGui::EndChild();

    const float footerTop = ImGui::GetCursorPosY();
    ImGui::Separator();
    ImGui::Spacing();
    ui::sectionLabel(ICON_PLAY, "CONTROLS");
    ImGui::Spacing();
    ui::drawPlaybackControls(ctx.run, settings);
    m_FooterHeight = ImGui::GetCursorPosY() - footerTop;

    // The workspace always shows what is selected: changing it rebuilds the runs, ready to play.
    if (changed && settings.complete())
        ctx.run.requestStart(settings);

    ImGui::PopStyleVar(3);
    ImGui::EndChild();
}

} // namespace Sortly
