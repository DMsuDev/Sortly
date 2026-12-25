// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sections.hpp"

#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Kit/Text.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>

#include <format>
#include <string>

namespace Sortly {

namespace {

// The value of a slider goes beside its title, where the grab cannot cover it.
void sliderTitle(const char* title, const std::string& value)
{
    const ui::ScopedFont font(ui::fonts::Label);
    ImGui::TextColored(ui::palette::getColor(ui::palette::Color::Muted), "%s", title);
    ui::rightAlignedOnLine(value, ui::palette::getColor(ui::palette::Color::TextBright));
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

void drawPlaybackSettings(RunSettings& settings, UiState& state, float width, bool touch)
{
    const float height = ui::controlHeight(touch);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(ImGui::GetStyle().FramePadding.x, (height - ImGui::GetFontSize()) * 0.5f));

    sliderTitle("Speed", std::format("{}", settings.speed));
    ImGui::SetNextItemWidth(width);
    drawSpeedSlider(settings);

    sliderTitle("Array size", std::format("{} values", settings.elementCount));
    ImGui::SetNextItemWidth(width);
    drawSizeSlider(settings, state);

    ImGui::PopStyleVar();
}

} // namespace Sortly
