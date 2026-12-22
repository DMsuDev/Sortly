// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/PlaybackBar.hpp"
#include "Sortly/Kit/UiKit.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Icons.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <algorithm>
#include <imgui.h>

namespace Sortly::ui {

namespace {

constexpr const char* kStartLabel = ICON_PLAY " Start";
constexpr const char* kPauseLabel = ICON_PAUSE " Pause";
constexpr const char* kStopLabel  = ICON_STOP " Stop";
constexpr const char* kBackLabel  = ICON_SKIP_BACK " Back";
constexpr const char* kNextLabel  = "Next " ICON_SKIP_FORWARD;
constexpr const char* kResetLabel = ICON_RESET "  Reset all";

constexpr float kStripMaxWidth = 560.0f; // Design pixels.

// Smaller type when a label would not fit its button in a narrow column.
ImFont* fontThatFits(float width)
{
    const ScopedFont body(fonts::Body);
    for (const char* label : { kStartLabel, kPauseLabel, kStopLabel })
        if (ImGui::CalcTextSize(label).x + scaled(4.0f) > width)
            return fonts::Label;
    return fonts::Body;
}

bool toolButton(const char* label, const char* tooltip, float width, bool enabled,
                ButtonKind kind = ButtonKind::Secondary, ImFont* font = nullptr)
{
    ImGui::BeginDisabled(!enabled);
    const bool pressed = iconButton(label, ImVec2(width, compactButtonHeight()), kind, font ? font : fonts::Body);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ui::setTooltip("%s", tooltip);
    return pressed;
}

} // namespace

void drawPlaybackControls(const RunController& run, const RunSettings& settings, UiState& state)
{
    const float gap   = ImGui::GetStyle().ItemSpacing.x;
    const float avail = ImGui::GetContentRegionAvail().x;
    const float third = (avail - gap * 2.0f) / 3.0f;
    const float half  = (avail - gap) / 2.0f;

    const bool hasRuns = run.canDrive(settings);
    ImFont*    font    = fontThatFits(third);

    if (toolButton(kStartLabel, "Play every algorithm (restarts if they all finished)", third, hasRuns,
                   ButtonKind::Primary, font))
        state.post(AppCommand::Play);

    ImGui::SameLine();
    if (toolButton(kPauseLabel, "Pause every algorithm", third, run.anyPlaying(), ButtonKind::Secondary, font))
        state.post(AppCommand::Pause);

    ImGui::SameLine();
    if (toolButton(kStopLabel, "Stop and go back to the unsorted data", third, hasRuns, ButtonKind::Secondary, font))
        state.post(AppCommand::Stop);

    if (toolButton(kBackLabel, "Undo one operation in every algorithm", half, hasRuns))
        state.post(AppCommand::StepBack);

    ImGui::SameLine();
    if (toolButton(kNextLabel, "Apply one operation in every algorithm", half, hasRuns))
        state.post(AppCommand::StepForward);

    if (toolButton(kResetLabel, "Rebuild every algorithm from the current settings", avail,
                   settings.complete()))
        state.post(AppCommand::ResetAll);
}

void drawPlaybackStrip(const RunController& run, const RunSettings& settings, UiState& state)
{
    const float full  = ImGui::GetContentRegionAvail().x;
    const float avail = std::min(full, scaled(kStripMaxWidth));
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (full - avail) * 0.5f);

    // The same tight metrics as the settings column, wherever the strip is drawn.
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, scaled(8.0f, 4.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, scaled(6.0f, 4.0f));

    const float gap   = ImGui::GetStyle().ItemSpacing.x;
    const float icon  = compactButtonHeight();
    const float third = (avail - icon * 3.0f - gap * 5.0f) / 3.0f;

    const bool hasRuns = run.canDrive(settings);
    ImFont*    font    = fontThatFits(third);

    if (toolButton(kStartLabel, "Play every algorithm (restarts if they all finished)", third, hasRuns,
                   ButtonKind::Primary, font))
        state.post(AppCommand::Play);
    ImGui::SameLine();
    if (toolButton(kPauseLabel, "Pause every algorithm", third, run.anyPlaying(), ButtonKind::Secondary, font))
        state.post(AppCommand::Pause);
    ImGui::SameLine();
    if (toolButton(kStopLabel, "Stop and go back to the unsorted data", third, hasRuns, ButtonKind::Secondary, font))
        state.post(AppCommand::Stop);
    ImGui::SameLine();
    if (toolButton(ICON_SKIP_BACK "##Back", "Undo one operation in every algorithm", icon, hasRuns))
        state.post(AppCommand::StepBack);
    ImGui::SameLine();
    if (toolButton(ICON_SKIP_FORWARD "##Next", "Apply one operation in every algorithm", icon, hasRuns))
        state.post(AppCommand::StepForward);
    ImGui::SameLine();
    if (toolButton(ICON_RESET "##Reset", "Rebuild every algorithm from the current settings", icon,
                   settings.complete()))
        state.post(AppCommand::ResetAll);

    ImGui::PopStyleVar(2);
}

} // namespace Sortly::ui
