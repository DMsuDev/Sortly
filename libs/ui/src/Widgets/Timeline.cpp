// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/Timeline.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/UiKit.hpp"
#include "Sortly/Model/Format.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <string>

namespace Sortly::ui {

namespace {

// Design pixels, except the width of Play, in button sides.
constexpr float kRowGap           = 6.0f;
constexpr float kButtonGap        = 6.0f;
constexpr float kGroupGap         = 12.0f; // Between the bar and its counter, and around the legend.
constexpr float kBarHeight        = 6.0f;
constexpr float kKnobRadius       = 7.0f;
constexpr float kMarkWidth        = 3.0f;
constexpr float kMarkHeight       = 14.0f;
constexpr float kMarkReach        = 5.0f; // How close the pointer has to be to a mark to name it.
constexpr float kSpeedSliderWidth = 110.0f;
constexpr float kSpeedSliderMin   = 80.0f; // It gives up this much to stay beside the buttons.
constexpr float kBarMinWidth      = 120.0f; // Shorter, the bar takes a row of its own.
constexpr float kPlayWidth        = 1.6f;

struct Layout
{
    float buttons     = 0.0f; // Width of the button group.
    float speed       = 0.0f; // Width of the speed label and slider.
    bool  oneRow      = false;
    bool  speedBeside = false; // Beside the buttons.
    float height      = 0.0f;
};

[[nodiscard]] float labelWidth(const char* text)
{
    const ScopedFont font(fonts::Label);
    return ImGui::CalcTextSize(text).x;
}

[[nodiscard]] std::string counterText(std::size_t step, std::size_t steps)
{
    return std::format("{} / {}", formatCount(step), formatCount(steps));
}

[[nodiscard]] Layout layoutFor(float width)
{
    const float side  = compactButtonHeight();
    const float group = scaled(kGroupGap);
    const float label = labelWidth("Speed 100") + scaled(kButtonGap);

    Layout layout;
    layout.buttons = side * (4.0f + kPlayWidth) + scaled(kButtonGap) * 4.0f;

    // With the counter at its longest, so the rows do not move when a longer recording arrives.
    const float counter = labelWidth(counterText(999'999, 999'999).c_str());
    const float room    = width - layout.buttons - counter - group * 3.0f - label - scaled(kBarMinWidth);
    layout.oneRow = room >= scaled(kSpeedSliderMin);
    if (layout.oneRow)
    {
        layout.speed  = label + std::min(room, scaled(kSpeedSliderWidth));
        layout.height = side;
        return layout;
    }

    layout.speed       = label + std::clamp(width - layout.buttons - group - label,
                                            scaled(kSpeedSliderMin), scaled(kSpeedSliderWidth));
    layout.speedBeside = width >= layout.buttons + layout.speed + group;
    layout.height      = side * 2.0f + scaled(kRowGap);
    if (!layout.speedBeside)
        layout.height += side + scaled(kRowGap);
    return layout;
}

// What the bar and its counter have between them.
[[nodiscard]] float barArea(const Layout& layout, float width)
{
    return layout.oneRow ? width - layout.buttons - layout.speed - scaled(kGroupGap) * 2.0f : width;
}

[[nodiscard]] float barLength(float area, std::size_t steps)
{
    // Room for the counter at its longest, so the bar keeps its length while it moves.
    const float counter = labelWidth(counterText(steps, steps).c_str());
    return std::max(area - counter - scaled(kGroupGap), 1.0f);
}

bool toolButton(const char* label, const char* tooltip, float width, bool enabled,
                ButtonKind kind = ButtonKind::Secondary)
{
    ImGui::BeginDisabled(!enabled);
    const bool pressed = iconButton(label, ImVec2(width, compactButtonHeight()), kind, fonts::Body);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        setTooltip("%s", tooltip);
    return pressed;
}

void drawButtons(const RunController& run, const RunSettings& settings, UiState& state)
{
    const float side    = compactButtonHeight();
    const bool  hasRuns = run.canDrive(settings);
    const bool  playing = run.anyPlaying();

    if (toolButton(ICON_RESET "##Reset", "Rebuild every algorithm from the current settings", side, settings.complete()))
        state.post(AppCommand::ResetAll);
    ImGui::SameLine();
    if (toolButton(ICON_SKIP_BACK "##Back", "Undo one operation in every algorithm", side, hasRuns))
        state.post(AppCommand::StepBack);
    ImGui::SameLine();
    if (toolButton(playing ? ICON_PAUSE "##Play" : ICON_PLAY "##Play",
                   playing ? "Pause every algorithm" : "Play every algorithm (restarts if they all finished)",
                   side * kPlayWidth, hasRuns, ButtonKind::Primary))
        state.post(AppCommand::TogglePlay);
    ImGui::SameLine();
    if (toolButton(ICON_SKIP_FORWARD "##Next", "Apply one operation in every algorithm", side, hasRuns))
        state.post(AppCommand::StepForward);
    ImGui::SameLine();
    if (toolButton(ICON_STOP "##Stop", "Stop and go back to the unsorted data", side, hasRuns))
        state.post(AppCommand::Stop);
}

void drawSpeed(RunSettings& settings, float width)
{
    const float side  = compactButtonHeight();
    const float label = labelWidth("Speed 100");
    const ImVec2 at   = ImGui::GetCursorScreenPos();
    {
        const ScopedFont font(fonts::Label);
        ImGui::SetCursorScreenPos(ImVec2(at.x, at.y + (side - ImGui::GetTextLineHeight()) * 0.5f));
        ImGui::TextColored(palette::getColor(palette::Color::Muted), "Speed %d", settings.speed);
    }
    ImGui::SetCursorScreenPos(ImVec2(at.x + label + scaled(kButtonGap), at.y));

    // As tall as the buttons beside it, which also makes it easy to touch.
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, (side - ImGui::GetFontSize()) * 0.5f));
    ImGui::SetNextItemWidth(width - label - scaled(kButtonGap));
    // AlwaysClamp: a value typed with Ctrl+click stays in range too.
    ImGui::SliderInt("##Speed", &settings.speed, RunSettings::kMinSpeed, RunSettings::kMaxSpeed, "",
                     ImGuiSliderFlags_AlwaysClamp);
    ImGui::PopStyleVar();
}

} // namespace

float Timeline::height(float width)
{
    return layoutFor(width).height;
}

Timeline::Bar Timeline::bar(float width, std::size_t steps)
{
    const Layout layout = layoutFor(width);
    return { .x     = layout.oneRow ? layout.buttons + scaled(kGroupGap) : 0.0f,
             .width = barLength(barArea(layout, width), steps), };
}

void Timeline::drawBar(const RunController& run, const RunSettings& settings, UiState& state, float width)
{
    const std::size_t total  = run.stepCount();
    const std::size_t step   = run.stepIndex();
    const float       side   = compactButtonHeight();
    const float       bar    = barLength(width, total);
    const ImVec2      origin = ImGui::GetCursorScreenPos();

    // Taller than what is drawn, so it is easy to grab.
    ImGui::BeginDisabled(!run.canDrive(settings) || total == 0);
    ImGui::InvisibleButton("##Timeline", ImVec2(bar, side));
    ImGui::EndDisabled();

    if (ImGui::IsItemActivated())
    {
        m_Resume = run.anyPlaying();
        state.post(AppCommand::Pause);
    }
    if (ImGui::IsItemActive() || ImGui::IsItemDeactivated())
    {
        const float fraction = std::clamp((ImGui::GetIO().MousePos.x - origin.x) / bar, 0.0f, 1.0f);
        const auto  target   = static_cast<std::size_t>(std::llround(static_cast<double>(fraction) * static_cast<double>(total)));
        if (ImGui::IsItemActivated() || target != m_Sought)
        {
            m_Sought = target;
            state.post(AppCommand::Seek, std::to_string(target));
        }
    }
    // Released at the end it stays there: playing would start every run over.
    if (ImGui::IsItemDeactivated() && m_Resume && m_Sought < total)
        state.post(AppCommand::Play);

    ImDrawList* dl       = ImGui::GetWindowDrawList();
    const float middle   = origin.y + side * 0.5f;
    const float half     = scaled(kBarHeight) * 0.5f;
    const float fraction = total > 0 ? static_cast<float>(step) / static_cast<float>(total) : 0.0f;
    const float head     = origin.x + bar * fraction;
    dl->AddRectFilled(ImVec2(origin.x, middle - half), ImVec2(origin.x + bar, middle + half),
                      palette::getColorU32(palette::Color::Track), half);
    if (step > 0)
        dl->AddRectFilled(ImVec2(origin.x, middle - half), ImVec2(head, middle + half),
                          palette::getColorU32(palette::Color::Accent), half);

    // Where each algorithm ends; with a single one it is the end of the bar.
    const float       pointer = ImGui::GetIO().MousePos.x;
    const bool        hovered = ImGui::IsItemHovered() || ImGui::IsItemActive();
    const auto        runs    = run.runs();
    std::string       named;
    for (std::size_t slot = 0; total > 0 && runs.size() > 1 && slot < runs.size(); ++slot)
    {
        if (!runs[slot].ready())
            continue;

        const std::size_t ends = runs[slot].playback.getTotalOperations();
        const float at = origin.x + (bar - scaled(kMarkWidth)) * static_cast<float>(ends) / static_cast<float>(total);
        dl->AddRectFilled(ImVec2(at, middle - scaled(kMarkHeight) * 0.5f),
                          ImVec2(at + scaled(kMarkWidth), middle + scaled(kMarkHeight) * 0.5f),
                          toU32(palette::getSlotColor(slot)));
        if (hovered && std::abs(pointer - at) <= scaled(kMarkReach))
            named += std::format("\n{} ends at step {}", sortrace::toString(runs[slot].type), formatCount(ends));
    }

    if (total > 0)
        dl->AddCircleFilled(ImVec2(head, middle), scaled(kKnobRadius), palette::getColorU32(palette::Color::Accent));

    if (hovered && total > 0)
    {
        const float over = std::clamp((pointer - origin.x) / bar, 0.0f, 1.0f);
        const auto  at   = static_cast<std::size_t>(std::llround(static_cast<double>(over) * static_cast<double>(total)));
        setTooltip("Step %s%s", formatCount(at).c_str(), named.c_str());
    }

    const std::string counter = counterText(step, total);
    const ScopedFont  font(fonts::Label);
    ImGui::SetCursorScreenPos(ImVec2(origin.x + width - ImGui::CalcTextSize(counter.c_str()).x,
                                     middle - ImGui::GetTextLineHeight() * 0.5f));
    ImGui::TextColored(palette::getColor(palette::Color::Muted), "%s", counter.c_str());
}

void Timeline::draw(const RunController& run, RunSettings& settings, UiState& state, float width)
{
    const Layout layout = layoutFor(width);
    const float  side   = compactButtonHeight();
    const float  gap    = scaled(kRowGap);
    const ImVec2 start  = ImGui::GetCursorScreenPos();

    ImGui::PushID("Timeline");
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, scaled(8.0f, 4.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(scaled(kButtonGap), gap));

    if (layout.oneRow)
    {
        drawButtons(run, settings, state);
        ImGui::SetCursorScreenPos(ImVec2(start.x + layout.buttons + scaled(kGroupGap), start.y));
        drawBar(run, settings, state, barArea(layout, width));
        ImGui::SetCursorScreenPos(ImVec2(start.x + width - layout.speed, start.y));
        drawSpeed(settings, layout.speed);
    }
    else
    {
        drawBar(run, settings, state, width);

        const float second = start.y + side + gap;
        ImGui::SetCursorScreenPos(ImVec2(layout.speedBeside ? start.x : start.x + (width - layout.buttons) * 0.5f, second));
        drawButtons(run, settings, state);
        if (layout.speedBeside)
        {
            ImGui::SetCursorScreenPos(ImVec2(start.x + width - layout.speed, second));
            drawSpeed(settings, layout.speed);
        }
        else
        {
            ImGui::SetCursorScreenPos(ImVec2(start.x, second + side + gap));
            drawSpeed(settings, width);
        }
    }

    ImGui::PopStyleVar(2);
    ImGui::PopID();

    // One item as large as the whole, so what follows goes below it.
    ImGui::SetCursorScreenPos(start);
    ImGui::Dummy(ImVec2(width, layout.height));
}

} // namespace Sortly::ui
