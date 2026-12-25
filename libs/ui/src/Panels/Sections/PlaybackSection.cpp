// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sections.hpp"

#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>

#include <algorithm>

namespace Sortly {

namespace {

// The name and value go beside the slider, where the grab cannot cover them.
void settingRow(const char* name, int value, float labelSpace, float width)
{
    const ImVec2 at = ImGui::GetCursorScreenPos();
    {
        const ui::ScopedFont font(ui::fonts::Label);
        ImGui::SetCursorScreenPos(ImVec2(at.x, at.y + (ImGui::GetFrameHeight() - ImGui::GetTextLineHeight()) * 0.5f));
        ImGui::TextColored(ui::palette::getColor(ui::palette::Color::Muted), "%s %d", name, value);
    }
    ImGui::SetCursorScreenPos(ImVec2(at.x + labelSpace, at.y));
    ImGui::SetNextItemWidth(width - labelSpace);
}

} // namespace

void drawSpeedSlider(RunSettings& settings)
{
    // AlwaysClamp: a value typed with Ctrl+click stays in range too.
    ImGui::SliderInt("##Speed", &settings.speed, RunSettings::kMinSpeed, RunSettings::kMaxSpeed, "",
                     ImGuiSliderFlags_AlwaysClamp);
}

void drawSizeSlider(RunSettings& settings, UiState& state)
{
    // Logarithmic: on a straight scale the small arrays would share the first few pixels.
    ImGui::SliderInt("##Elements", &settings.elementCount, RunSettings::kMinElements, RunSettings::kMaxElements, "",
                     ImGuiSliderFlags_AlwaysClamp | ImGuiSliderFlags_Logarithmic);
    // Rebuilding while the slider is dragged would restart every algorithm on each frame.
    if (ImGui::IsItemDeactivatedAfterEdit())
        state.post(AppCommand::ResetAll);
}

void drawPlaybackSettings(RunSettings& settings, UiState& state, float width)
{
    // Low rows: the window covers the charts it is meant to tune.
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(0.0f, (ui::compactButtonHeight() - ImGui::GetFontSize()) * 0.5f));

    float labelSpace = 0.0f;
    {
        const ui::ScopedFont font(ui::fonts::Label);
        labelSpace = std::max(ImGui::CalcTextSize("Speed 100").x, ImGui::CalcTextSize("Size 1024").x) +
                     ImGui::GetStyle().ItemSpacing.x;
    }

    settingRow("Speed", settings.speed, labelSpace, width);
    drawSpeedSlider(settings);
    settingRow("Size", settings.elementCount, labelSpace, width);
    drawSizeSlider(settings, state);

    ImGui::PopStyleVar();
}

} // namespace Sortly
