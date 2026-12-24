// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "ControlsPanel.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Icons.hpp"
#include "Sortly/Theme/UiTheme.hpp"
#include "Sortly/Kit/UiKit.hpp"

#include <sortrace/algorithms/registry.hpp>

#include <imgui.h>

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <format>
#include <string>

namespace Sortly {

namespace {

// Design pixels.
constexpr float kAlgorithmRowHeight = 38.0f;
constexpr float kAlgorithmRowGap    = 8.0f;
constexpr float kSeparatorPadding   = 6.0f; // Above and below each separator.

void sectionSeparator()
{
    ImGui::Dummy(ImVec2(0.0f, ui::scaled(kSeparatorPadding)));
    ImGui::Separator();
    ImGui::Dummy(ImVec2(0.0f, ui::scaled(kSeparatorPadding)));
}

/// The value of a slider goes beside its title, where the grab cannot cover it.
void sliderValue(const std::string& text)
{
    const ui::ScopedFont font(ui::fonts::Label);
    ui::rightAlignedOnLine(text, ui::palette::getColor(ui::palette::Color::TextBright));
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

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                        ImVec2(ImGui::GetStyle().ItemSpacing.x, ui::scaled(kAlgorithmRowGap)));
    bool changed = false;
    for (const auto& info : sortrace::algorithms())
    {
        const auto found = std::ranges::find(settings.algorithms, info.type);
        const bool selected = found != settings.algorithms.end();
        // With several slots, a full selection must be released before another algorithm can join.
        const bool locked = !selected && settings.algorithms.size() >= settings.capacity() && settings.capacity() > 1;

        const auto slot = static_cast<std::size_t>(found - settings.algorithms.begin());

        ImGui::BeginDisabled(locked);
        char label[128];
        const auto [out, _] = std::format_to_n(label, sizeof(label) - 1, "{}", info.meta.name);
        *out = '\0';

        if (ui::chip(label, info.meta.complexity, selected, ui::palette::getSlotColor(slot),
                     ImVec2(-1.0f, ui::scaled(kAlgorithmRowHeight))))
            changed |= settings.toggle(info.type);
        ImGui::EndDisabled();
    }
    ImGui::PopStyleVar();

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
bool drawArraySettings(RunSettings& settings, UiState& state)
{
    ui::sectionLabel(ICON_SLIDERS, "ARRAY SETTINGS");
    ImGui::Spacing();

    bool changed = false;

    ImGui::TextUnformatted("Array size");
    sliderValue(std::format("{} values", settings.elementCount));
    ImGui::SetNextItemWidth(-1.0f);
    // Logarithmic: on a straight scale the small arrays would share the first few pixels.
    ImGui::SliderInt("##Elements", &settings.elementCount,
                     RunSettings::kMinElements, RunSettings::kMaxElements, "",
                     ImGuiSliderFlags_AlwaysClamp | ImGuiSliderFlags_Logarithmic);
    // Rebuilding while the slider is dragged would restart every algorithm on each frame.
    if (ImGui::IsItemDeactivatedAfterEdit())
        changed = true;

    ImGui::Spacing();
    if (ui::iconButton(ICON_SHUFFLE "  New array", ImVec2(-1.0f, ui::compactButtonHeight()), ui::ButtonKind::Secondary, ui::fonts::Body))
        state.post(AppCommand::NewArray);
    if (ImGui::IsItemHovered())
        ui::setTooltip("Every algorithm sorts the same data, and keeps it until you ask for a new array.");

    return changed;
}

} // namespace

void ControlsPanel::draw(UiContext& ctx)
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ui::scaled(16.0f, 14.0f));
    ImGui::BeginChild("Controls", ImVec2(ctx.width, ctx.height),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();

    // Compact metrics for everything in the sidebar: checkboxes, sliders and buttons.
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ui::scaled(8.0f, 4.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,  ui::scaled(8.0f, 4.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize,  ui::scaled(10.0f));

    RunSettings& settings = ctx.settings;
    bool changed = false;

    ui::beginScrollArea("##Settings", 0.0f);
    changed |= drawAlgorithmList(settings);
    sectionSeparator();
    changed |= drawArraySettings(settings, ctx.state);
    ImGui::EndChild();

    // The workspace always shows what is selected: changing it rebuilds the runs, ready to play.
    if (changed)
        ctx.state.post(AppCommand::ResetAll);

    ImGui::PopStyleVar(3);
    ImGui::EndChild();
}

} // namespace Sortly
