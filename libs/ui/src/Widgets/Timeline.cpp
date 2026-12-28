// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/Timeline.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/Effects.hpp"
#include "Sortly/Kit/UiKit.hpp"
#include "Sortly/Model/Format.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include "../Panels/Sections/Sections.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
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
constexpr float kSliderWidth      = 90.0f;
constexpr float kPlayWidth        = 1.6f;

using layout::DockMode;

struct Layout
{
    DockMode mode    = DockMode::Full;
    float    side    = 0.0f; // Height of every control, and width of the square buttons.
    float    buttons = 0.0f; // Width of the button group before the bar.
    float    trail   = 0.0f; // What follows the bar in its row, the gap before it included.
    float    height  = 0.0f;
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

// A slider with its name and value before it.
[[nodiscard]] float settingWidth(const char* longest)
{
    return labelWidth(longest) + scaled(kButtonGap) + scaled(kSliderWidth);
}

[[nodiscard]] Layout layoutFor(float width, bool touch, bool withArray)
{
    const float side  = controlHeight(touch);
    const float gap   = scaled(kButtonGap);
    const float group = scaled(kGroupGap);

    const float buttons = side * (3.0f + kPlayWidth) + gap * 3.0f;
    // Without the array, speed alone follows the bar and there is nothing to fold.
    const float speed   = group + settingWidth("Speed 100");
    const float full    = withArray ? speed + group * 2.0f + settingWidth("Size 1024") + side : speed;
    const float folded  = withArray ? group + side * 2.0f + gap : speed;
    // With the counter at its longest, so nothing moves when a longer recording arrives.
    const float before = buttons + group * 2.0f + labelWidth(counterText(999'999, 999'999).c_str());

    Layout result;
    result.mode = layout::dockMode(width,
                                   { .full   = touch ? std::numeric_limits<float>::max() : before + full,
                                     .folded = before + folded, },
                                   scaled(layout::kDockBarMinWidth));
    // Two rows means little room, so the buttons there are as large as for a finger.
    result.side    = result.mode == DockMode::TwoRows ? controlHeight(true) : side;
    result.buttons = buttons;
    result.trail   = result.mode == DockMode::Full ? full : folded;
    result.height  = result.mode == DockMode::TwoRows ? result.side * 2.0f + scaled(kRowGap) : side;
    return result;
}

// What the bar and its counter have between them.
[[nodiscard]] float barArea(const Layout& layout, float width)
{
    return layout.mode == DockMode::TwoRows ? width : width - layout.buttons - scaled(kGroupGap) - layout.trail;
}

[[nodiscard]] float barLength(float area, std::size_t steps)
{
    // Room for the counter at its longest, so the bar keeps its length while it moves.
    const float counter = labelWidth(counterText(steps, steps).c_str());
    return std::max(area - counter - scaled(kGroupGap), 1.0f);
}

bool toolButton(const char* label, const char* tooltip, const ImVec2& size, bool enabled,
                ButtonKind kind = ButtonKind::Secondary)
{
    ImGui::BeginDisabled(!enabled);
    const bool pressed = iconButton(label, size, kind, fonts::Body);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        setTooltip("%s", tooltip);
    return pressed;
}

// Back to the start, one step back, play or pause, one step on.
void drawTransport(const RunController& run, const RunSettings& settings, UiState& state, float unit, float height)
{
    const bool hasRuns = run.canDrive(settings);
    const bool playing = run.anyPlaying();

    if (toolButton(ICON_RESET "##Reset", "Back to the unsorted data", ImVec2(unit, height), hasRuns))
        state.post(AppCommand::Stop);
    ImGui::SameLine();
    if (toolButton(ICON_SKIP_BACK "##Back", "Undo one operation in every algorithm", ImVec2(unit, height), hasRuns))
        state.post(AppCommand::StepBack);
    ImGui::SameLine();
    if (toolButton(playing ? ICON_PAUSE "##Play" : ICON_PLAY "##Play",
                   playing ? "Pause every algorithm" : "Play every algorithm (restarts if they all finished)",
                   ImVec2(unit * kPlayWidth, height), hasRuns, ButtonKind::Primary))
        state.post(AppCommand::TogglePlay);
    ImGui::SameLine();
    if (toolButton(ICON_SKIP_FORWARD "##Next", "Apply one operation in every algorithm", ImVec2(unit, height), hasRuns))
        state.post(AppCommand::StepForward);
}

void drawFold(const RunSettings& settings, UiState& state, const ImVec2& size)
{
    const bool open = state.section == ui::Section::Playback;
    if (iconButton(ICON_SLIDERS "##Playback", size, open ? ButtonKind::Tinted : ButtonKind::Secondary, fonts::Body))
        state.toggleSection(ui::Section::Playback);
    if (!open && ImGui::IsItemHovered()) // Open, its window shows both.
        setTooltip("Speed %d, size %d", settings.speed, settings.elementCount);
}

void drawNewArray(const RunSettings& settings, UiState& state, const ImVec2& size)
{
    if (toolButton(ICON_SHUFFLE "##NewArray",
                   "New array. Every algorithm sorts the same data, and keeps it until you ask for a new one.",
                   size, settings.complete()))
        state.post(AppCommand::NewArray);
}

// The name and value of a slider, centered on a row @p height tall; the slider follows.
void settingLabel(const char* name, int value, float labelSpace, float height)
{
    const ImVec2 at = ImGui::GetCursorScreenPos();
    {
        const ScopedFont font(fonts::Label);
        ImGui::SetCursorScreenPos(ImVec2(at.x, at.y + (height - ImGui::GetTextLineHeight()) * 0.5f));
        ImGui::TextColored(palette::getColor(palette::Color::Muted), "%s %d", name, value);
    }
    ImGui::SetCursorScreenPos(ImVec2(at.x + labelSpace + scaled(kButtonGap), at.y));
    ImGui::SetNextItemWidth(scaled(kSliderWidth));
}

// Speed and size beside the bar, with New array at the right end.
void drawSettings(RunSettings& settings, UiState& state, const ImVec2& at, float side, bool withArray)
{
    const float speed = labelWidth("Speed 100");
    const float size  = labelWidth("Size 1024");
    const float group = scaled(kGroupGap);

    // As tall as the buttons beside them, which also makes them easy to grab.
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, (side - ImGui::GetFontSize()) * 0.5f));
    ImGui::SetCursorScreenPos(at);
    settingLabel("Speed", settings.speed, speed, side);
    drawSpeedSlider(settings);
    if (!withArray)
    {
        ImGui::PopStyleVar();
        return;
    }

    const float second = at.x + settingWidth("Speed 100") + group;
    ImGui::SetCursorScreenPos(ImVec2(second, at.y));
    settingLabel("Size", settings.elementCount, size, side);
    drawSizeSlider(settings, state);
    ImGui::PopStyleVar();

    ImGui::SetCursorScreenPos(ImVec2(second + settingWidth("Size 1024") + group, at.y));
    drawNewArray(settings, state, ImVec2(side, side));
}

} // namespace

layout::DockMode Timeline::mode(float width, bool touch, bool withArray)
{
    return layoutFor(width, touch, withArray).mode;
}

float Timeline::height(float width, bool touch, bool withArray)
{
    return layoutFor(width, touch, withArray).height;
}

Timeline::Bar Timeline::bar(float width, std::size_t steps, bool touch, bool withArray)
{
    const Layout layout = layoutFor(width, touch, withArray);
    return { .x     = layout.mode == DockMode::TwoRows ? 0.0f : layout.buttons + scaled(kGroupGap),
             .width = barLength(barArea(layout, width), steps), };
}

void Timeline::drawBar(const RunController& run, const RunSettings& settings, UiState& state, float width,
                       float height)
{
    const std::size_t total  = run.stepCount();
    const std::size_t step   = run.stepIndex();
    const float       bar    = barLength(width, total);
    const ImVec2      origin = ImGui::GetCursorScreenPos();

    // Taller than what is drawn, so it is easy to grab.
    ImGui::BeginDisabled(!run.canDrive(settings) || total == 0);
    ImGui::InvisibleButton("##Timeline", ImVec2(bar, height));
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
    const float middle   = origin.y + height * 0.5f;
    const float half     = scaled(kBarHeight) * 0.5f;
    const float fraction = total > 0 ? static_cast<float>(step) / static_cast<float>(total) : 0.0f;
    const float head     = origin.x + bar * fraction;
    dl->AddRectFilled(ImVec2(origin.x, middle - half), ImVec2(origin.x + bar, middle + half),
                      palette::getColorU32(palette::Color::Track), half);
    if (step > 0)
        gradientRect(*dl, ImVec2(origin.x, middle - half), ImVec2(head, middle + half),
                     palette::getColor(palette::Color::Accent), palette::getColor(palette::Color::AccentEnd), half, false);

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
                          toU32(palette::getSlotColor(runs[slot].color)));
        if (hovered && std::abs(pointer - at) <= scaled(kMarkReach))
            named += std::format("\n{} ends at step {}", sortrace::toString(runs[slot].type), formatCount(ends));
    }

    if (total > 0)
    {
        const float  radius = scaled(kKnobRadius);
        const ImVec2 knobMin(head - radius, middle - radius);
        const ImVec2 knobMax(head + radius, middle + radius);
        dropShadow(*dl, knobMin, knobMax, radius, scaled(5.0f), scaled(2.0f));
        glow(*dl, knobMin, knobMax, radius, scaled(10.0f), palette::getColor(palette::Color::AccentEnd), 0.55f);
        dl->AddCircleFilled(ImVec2(head, middle), radius, palette::getColorU32(palette::Color::AccentEnd));
    }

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

void Timeline::draw(const RunController& run, RunSettings& settings, UiState& state, float width, bool touch,
                    bool withArray)
{
    const Layout layout = layoutFor(width, touch, withArray);
    const float  side   = layout.side;
    const float  gap    = scaled(kButtonGap);
    const ImVec2 start  = ImGui::GetCursorScreenPos();

    ImGui::PushID("Timeline");
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, scaled(8.0f, 4.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(gap, scaled(kRowGap)));

    if (layout.mode == DockMode::TwoRows)
    {
        drawBar(run, settings, state, width, side);

        // Six buttons, centered; narrower than them all, they share the width.
        constexpr float kUnits = 5.0f + kPlayWidth;
        const float     unit   = std::min(side, (width - gap * 5.0f) / kUnits);
        ImGui::SetCursorScreenPos(ImVec2(start.x + (width - unit * kUnits - gap * 5.0f) * 0.5f,
                                         start.y + side + scaled(kRowGap)));
        drawTransport(run, settings, state, unit, side);
        ImGui::SameLine();
        drawFold(settings, state, ImVec2(unit, side));
        ImGui::SameLine();
        drawNewArray(settings, state, ImVec2(unit, side));
    }
    else
    {
        drawTransport(run, settings, state, side, side);
        ImGui::SetCursorScreenPos(ImVec2(start.x + layout.buttons + scaled(kGroupGap), start.y));
        drawBar(run, settings, state, barArea(layout, width), side);

        const ImVec2 trail(start.x + width - layout.trail + scaled(kGroupGap), start.y);
        if (layout.mode == DockMode::Full)
        {
            drawSettings(settings, state, trail, side, withArray);
        }
        else
        {
            ImGui::SetCursorScreenPos(trail);
            drawFold(settings, state, ImVec2(side, side));
            ImGui::SameLine();
            drawNewArray(settings, state, ImVec2(side, side));
        }
    }

    ImGui::PopStyleVar(2);
    ImGui::PopID();

    // One item as large as the whole, so what follows goes below it.
    ImGui::SetCursorScreenPos(start);
    ImGui::Dummy(ImVec2(width, layout.height));
}

} // namespace Sortly::ui
