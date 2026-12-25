// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/RunCard.hpp"
#include "Sortly/Widgets/ArrayPlot.hpp"
#include "Sortly/Kit/Effects.hpp"
#include "Sortly/Layout/Metrics.hpp"
#include "Sortly/Kit/UiKit.hpp"

#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include "Sortly/Scaling.hpp"
#include "Sortly/SortTypes.hpp"

#include <imgui.h>

#include <algorithm>
#include <format>
#include <string>
#include <string_view>

namespace Sortly::ui {

namespace {

// Layout metrics in design pixels.
constexpr float kCardPaddingX      = 14.0f;
constexpr float kCardPaddingY      = 12.0f;
constexpr float kHeaderHeight      = 32.0f;
constexpr float kMinPlotWidth      = 80.0f;
constexpr float kMinPlotHeight     = 60.0f;
constexpr float kMinPlotAspect     = 1.35f;
constexpr float kMinTextGap        = 8.0f;
constexpr double kGappedBarWidth   = 0.78; // Relative to the slot of each bar.
constexpr float kTitleMark         = 10.0f; // Square before the title, and the state when it is a dot.
constexpr float kTitleGap          = 8.0f;  // Between the square and the title.
constexpr float kHaloSpread        = 22.0f;

struct StateTag
{
    std::string label;
    ImVec4      color = ImVec4(0.0f, 0.0f, 0.0f, 1.0f);
};

[[nodiscard]] StateTag stateOf(const Run& run, const RunVisual* visual)
{
    if (run.error != RunError::None)
        return { .label = "Error", .color = palette::getColor(palette::Color::Danger) };
    if (run.computing || !run.session)
        return { .label = "Computing", .color = palette::getColor(palette::Color::Warning) };

    const SortPlayback& playback = run.playback;
    // Rounded down, so it never reads 100% before the last step.
    const int percent = static_cast<int>(playback.getProgress() * 100.0f);
    const auto at = [percent](const char* name, palette::Color color) {
        return StateTag{ .label = std::format("{} {}%", name, percent), .color = palette::getColor(color) };
    };

    if (playback.isPaused())
        return at("Paused", palette::Color::Warning);
    if (playback.isFinished() && visual && visual->sweepDone())
        return { .label = "Sorted", .color = palette::getColor(palette::Color::Success) };
    if (playback.isPlaying() || playback.isFinished())
        return at("Running", palette::Color::Info);
    return { .label = "Ready", .color = palette::getColor(palette::Color::Muted) };
}

[[nodiscard]] std::string_view runErrorText(RunError error) noexcept
{
    switch (error)
    {
        case RunError::NoAlgorithm:     return "That algorithm is not available.";
        case RunError::NoData:          return "The dataset is empty.";
        case RunError::TooLarge:        return "The dataset is too large for this algorithm.";
        case RunError::AlgorithmFailed: return "The algorithm failed unexpectedly.";
        case RunError::PlaybackFailed:  return "Could not prepare playback.";
        case RunError::Unknown:
        case RunError::None:            break;
    }
    return "Could not create this run.";
}

// The card's surface: its shadow, its halo and a shade of its own color from the top. Drawn in the
// parent's list, so the card does not clip what spills out of it.
void drawCardSurface(const ImVec2& size, const ImVec4& color)
{
    ImDrawList&  list     = *ImGui::GetWindowDrawList();
    const ImVec2 min      = ImGui::GetCursorScreenPos();
    const ImVec2 max(min.x + size.x, min.y + size.y);
    const float  rounding = ImGui::GetStyle().ChildRounding;
    const float  spread   = scaled(kHaloSpread);

    // The cards fill their area, so the halo may spill out of it: by the margin above, under the top
    // bar, and as far as it reaches elsewhere. Not past an edge that cuts the card: it is scrolled
    // away there, and the legend under the cards would be painted over.
    const ImVec2 clipMin = list.GetClipRectMin();
    const ImVec2 clipMax = list.GetClipRectMax();
    const float  above   = min.y >= clipMin.y ? scaled(layout::kContentMargin) : 0.0f;
    const float  below   = max.y <= clipMax.y ? spread : 0.0f;
    list.PushClipRect(ImVec2(clipMin.x - spread, clipMin.y - above), ImVec2(clipMax.x + spread, clipMax.y + below),
                      false);

    dropShadow(list, min, max, rounding, scaled(16.0f), scaled(6.0f));
    glow(list, min, max, rounding, spread, color, 0.18f, scaled(4.0f));

    const float   tint = 0.06f + 0.06f * currentGlow();
    const ImVec4& base = palette::getColor(palette::Color::Surface);
    const ImVec4  top(base.x + (color.x - base.x) * tint, base.y + (color.y - base.y) * tint,
                      base.z + (color.z - base.z) * tint, 1.0f);
    gradientRect(list, min, max, top, palette::getColor(palette::Color::SurfaceHi), rounding, true);
    list.PopClipRect();
}

/// The state without its name, for a card too narrow for the pill.
void drawStateDot(const StateTag& state, float height)
{
    const float  size = scaled(kTitleMark);
    const ImVec2 pos  = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(size, height));
    ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(pos.x + size * 0.5f, pos.y + height * 0.5f), size * 0.5f,
                                                toU32(state.color));
    if (ImGui::IsItemHovered())
        setTooltip("%s", state.label.c_str());
}

void drawHeader(const Run& run, const RunVisual* visual, const ImVec4& color)
{
    const StateTag state = stateOf(run, visual);
    const float    pillW = pillWidth(state.label);

    const std::string title(sortrace::toString(run.type));
    float titleHeight = 0.0f;
    bool  pillFits    = true;

    {
        const ScopedFont font(fonts::Heading);
        titleHeight = ImGui::GetTextLineHeight();
        pillFits    = scaled(kTitleMark + kTitleGap + kMinTextGap) + ImGui::CalcTextSize(title.c_str()).x + pillW
                      <= ImGui::GetContentRegionAvail().x;

        const float  dot         = scaled(kTitleMark);
        const ImVec2 pos         = ImGui::GetCursorScreenPos();

        ImGui::GetWindowDrawList()->AddRectFilled(
            ImVec2(pos.x, pos.y + (titleHeight - dot) * 0.5f),
            ImVec2(pos.x + dot, pos.y + (titleHeight + dot) * 0.5f),
            toU32(color), scaled(2.0f));

        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + dot + scaled(kTitleGap));
        ImGui::TextUnformatted(title.c_str());
    }

    ImGui::SameLine(ImGui::GetContentRegionMax().x - (pillFits ? pillW : scaled(kTitleMark)));
    if (pillFits)
        pill(state.label, state.color);
    else
        drawStateDot(state, titleHeight);
}

void drawBody(const Run& run, const RunVisual* visual, const ChartSettings& chart, const ImVec4& color)
{
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const ImVec2 plot(std::max(scaled(kMinPlotWidth), avail.x), std::max(scaled(kMinPlotHeight), avail.y));

    const ArrayPlotState plotState{
        .motion = visual ? &visual->motion : nullptr,
        .fade   = visual ? &visual->fade : nullptr,
        .sweepSeconds = visual ? visual->sweepSeconds : 0.0f,
        .reveal = visual ? &visual->reveal : nullptr,
    };

    arrayPlot("##Plot", run.currentData(), plotState,
              { .accentColor = color,
                .view        = chart.view,
                .barWidth    = chart.gap ? kGappedBarWidth : 1.0,
                .filledLines = chart.filledLines,
                .cellGap     = chart.gap,
                .downsample  = chart.downsample, }, plot);
}

void drawError(std::string_view message)
{
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x);
    {
        const ScopedColor text(ImGuiCol_Text, palette::getColor(palette::Color::Danger));
        ImGui::TextUnformatted(message.data(), message.data() + message.size());
    }
    ImGui::PopTextWrapPos();
}

} // namespace

std::string cardState(const Run& run, const RunVisual* visual)
{
    return stateOf(run, visual).label;
}

void drawRunCard(const Run& run, const RunVisual* visual, const ChartSettings& chart, const ImVec2& size)
{
    const ImVec4 color = palette::getSlotColor(run.color);

    ImGui::PushID(static_cast<int>(run.type)); // An algorithm is in the comparison once.
    {
        drawCardSurface(size, color);
        const ScopedColor bg    (ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        const ScopedColor border(ImGuiCol_Border,  palette::withAlpha(color, 0.55f));

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, scaled(kCardPaddingX, kCardPaddingY));
        ImGui::BeginChild("Card", size, ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PopStyleVar();

        drawHeader(run, visual, color);
        ImGui::Spacing();

        if (run.error != RunError::None)
            drawError(runErrorText(run.error));
        else if (run.session)
            drawBody(run, visual, chart, color);

        ImGui::EndChild();
    }
    ImGui::PopID();
}

ImVec2 cardChrome()
{
    return scaled(2.0f * kCardPaddingX, 2.0f * kCardPaddingY + kHeaderHeight);
}

float maxUsefulCardHeight(float cardWidth)
{
    const ImVec2 chrome = cardChrome();
    return (cardWidth - chrome.x) / kMinPlotAspect + chrome.y;
}

} // namespace Sortly::ui
