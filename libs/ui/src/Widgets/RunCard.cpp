// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/RunCard.hpp"
#include "Sortly/Widgets/ArrayPlot.hpp"
#include "Sortly/Kit/UiKit.hpp"

#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Model/Format.hpp"
#include "Sortly/Model/Metric.hpp"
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
constexpr float kStatsWidth        = 112.0f;
constexpr float kPlotGap           = 10.0f;
constexpr float kFooterHeight      = 56.0f;
constexpr float kMinPlotWidth      = 80.0f;
constexpr float kMinPlotHeight     = 60.0f;
constexpr float kViablePlotWidth   = 260.0f; // Smaller next to the column, the plot looks squeezed.
constexpr float kViablePlotHeight  = 140.0f; // Shorter, the column loses its last rows.
constexpr float kMinPlotAspect     = 1.35f;
constexpr float kStatsButtonHeight = 20.0f;
constexpr float kStatsPopupWidth   = 200.0f;
constexpr float kStatsButtonWidth  = 62.0f;
constexpr float kMinTextGap        = 8.0f;
constexpr double kGappedBarWidth   = 0.78; // Relative to the slot of each bar.
constexpr float kTitleMark         = 10.0f; // Square before the title, and the state when it is a dot.
constexpr float kTitleGap          = 8.0f;  // Between the square and the title.

struct StateTag
{
    const char* label = nullptr;                        // Label for the state
    ImVec4      color = ImVec4(0.0f, 0.0f, 0.0f, 1.0f); // Color associated with the state
};

[[nodiscard]] StateTag stateOf(const Run& run, const RunVisual* visual)
{
    if (run.error != RunError::None)
        return { .label = "ERROR", .color = palette::getColor(palette::Color::Danger) };
    if (run.computing || !run.session)
        return { .label = "BUILDING", .color = palette::getColor(palette::Color::Warning) };

    const SortPlayback& playback = run.playback;
    if (playback.isPlaying())  return { .label = "RUNNING", .color = palette::getColor(palette::Color::Info) };
    if (playback.isPaused())   return { .label = "PAUSED",  .color = palette::getColor(palette::Color::Warning) };
    if (playback.isFinished())
    {
        return (visual && visual->sweepDone())
            ? StateTag{ .label = "SORTED",  .color = palette::getColor(palette::Color::Success) }
            : StateTag{ .label = "RUNNING", .color = palette::getColor(palette::Color::Info) };
    }
    return { .label = "READY", .color = palette::getColor(palette::Color::Muted) };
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

[[nodiscard]] ImVec4 cardBackground(const ImVec4& accent)
{
    constexpr float kTint = 0.03f; // Accent-base blend tint factor
    const ImVec4&   base  = palette::getColor(palette::Color::Surface);
    return {
        base.x + (accent.x - base.x) * kTint,
        base.y + (accent.y - base.y) * kTint,
        base.z + (accent.z - base.z) * kTint,
        1.0f
    };
}

[[nodiscard]] std::string metricText(const Run& run, Metric metric)
{
    return run.ready() ? formatMetric(run.session->getStatistics(), metric) : std::string("-");
}

[[nodiscard]] float spaceLeftOnLine()
{
    return ImGui::GetContentRegionMax().x - (ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x);
}

void drawStatRow(const char* label, std::string_view value)
{
    {
        const ScopedFont font(fonts::Label);
        ImGui::TextColored(palette::getColor(palette::Color::Muted), "%s", label);
    }
    rightAlignedOnLine(value, palette::getColor(palette::Color::TextBright));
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
        setTooltip("%s", state.label);
}

void drawHeader(std::size_t slot, const Run& run, const RunVisual* visual, const ImVec4& color)
{
    const StateTag state = stateOf(run, visual);
    const float    pillW = pillWidth(state.label);

    std::string title = std::format("{}. {}", slot + 1, sortrace::toString(run.type));
    float titleHeight = 0.0f;
    bool  pillFits    = true;

    {
        const ScopedFont font(fonts::Heading);
        titleHeight = ImGui::GetTextLineHeight();
        pillFits    = scaled(kTitleMark + kTitleGap + kMinTextGap) + ImGui::CalcTextSize(title.c_str()).x + pillW
                      <= ImGui::GetContentRegionAvail().x;
        if (!pillFits) // The square already has the color of the slot; its number is the first thing to go.
            title = sortrace::toString(run.type);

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

// ---------------------------------------------------------------------------
// Responsive body
// ---------------------------------------------------------------------------

void drawStatsColumn(const Run& run, float height)
{
    ImGui::BeginChild("##Stats", ImVec2(scaled(kStatsWidth), height), ImGuiChildFlags_None,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    {
        const ScopedFont font(fonts::Label);
        ImGui::TextColored(palette::getColor(palette::Color::TextDim), "STATISTICS");
    }
    ImGui::Dummy(ImVec2(0.0f, scaled(2.0f)));

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, scaled(6.0f, 5.0f));
    for (const Metric metric : kMetrics)
    {
        if (ImGui::GetCursorPosY() + ImGui::GetTextLineHeight() > height)
            break;

        // The column is narrow: the labels carry the unit and long counts are shortened.
        const char* label = metricShortLabel(metric);
        std::string value = "-";
        if (run.ready())
        {
            float taken = ImGui::GetStyle().ItemSpacing.x;
            {
                const ScopedFont font(fonts::Label);
                taken += ImGui::CalcTextSize(label).x;
            }
            value = fittedMetric(run.session->getStatistics(), metric, ImGui::GetContentRegionAvail().x - taken);
        }
        drawStatRow(label, value);
    }
    ImGui::PopStyleVar();

    ImGui::EndChild();
}

void drawStatsContent(const Run& run)
{
    {
        const ScopedFont font(fonts::Label);
        ImGui::TextColored(palette::getColor(palette::Color::TextDim), "STATISTICS");
    }
    ImGui::Dummy(ImVec2(0.0f, scaled(2.0f)));

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, scaled(6.0f, 5.0f));
    for (const Metric metric : kMetrics)
        drawStatRow(metricShortLabel(metric), metricText(run, metric));
    if (run.session)
        drawStatRow("Complexity", run.session->getAlgorithmComplexity());
    ImGui::PopStyleVar();
}

void drawStatsButton(const Run& run, const ImVec4& color)
{
    constexpr const char* kPopupId = "##StatsPopup";
    const ImVec2 size = scaled(kStatsButtonWidth, kStatsButtonHeight);

    ImGui::SameLine(ImGui::GetContentRegionMax().x - size.x);

    bool clicked = false;
    {
        const ScopedColor bg    (ImGuiCol_Button,        palette::withAlpha(color, 0.12f));
        const ScopedColor hover (ImGuiCol_ButtonHovered, palette::withAlpha(color, 0.18f));
        const ScopedColor active(ImGuiCol_ButtonActive,  palette::withAlpha(color, 0.30f));
        const ScopedColor text  (ImGuiCol_Text,          color);
        const ScopedFont  font  (fonts::Label);

        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
        clicked = ImGui::Button(ICON_INFO " Stats##StatsButton", size);
        ImGui::PopStyleVar();
    }

    const bool   hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort);
    const ImVec2 anchor(ImGui::GetItemRectMax().x, ImGui::GetItemRectMin().y - scaled(6.0f));

    if (clicked)
        ImGui::OpenPopup(kPopupId);

    const bool pinned = ImGui::IsPopupOpen(kPopupId);
    if (!pinned && !hovered)
        return;

    ImGui::SetNextWindowPos(anchor, ImGuiCond_Always, ImVec2(1.0f, 1.0f));
    ImGui::SetNextWindowSize(ImVec2(scaled(kStatsPopupWidth), 0.0f));

    if (pinned)
    {
        if (beginPopup(kPopupId))
        {
            drawStatsContent(run);
            ImGui::EndPopup();
        }
    }
    else if (beginTooltip())
    {
        drawStatsContent(run);
        ImGui::EndTooltip();
    }
}

void drawFooter(const Run& run, const ImVec4& color, bool compact)
{
    const bool  ready    = run.ready();
    const float progress = ready ? run.playback.getProgress() : 0.0f;

    ImGui::Spacing();
    progressBar(progress, scaled(6.0f), &color);

    char caption[96];
    if (ready)
    {
        const SortPlayback& playback = run.playback;
        const auto [out, _] = std::format_to_n(
            caption, sizeof(caption) - 1,
            "{:.0f}%  \xC2\xB7  {} / {}{}",
            static_cast<double>(progress) * 100.0,
            formatCount(playback.getCurrentOperationIndex()),
            formatCount(playback.getTotalOperations()),
            compact ? "" : " steps");
        *out = '\0';
    }
    else
    {
        const std::string_view msg = compact ? "Building..." : "Building the operation timeline...";
        const auto [out, _] = std::format_to_n(caption, sizeof(caption) - 1, "{}", msg);
        *out = '\0';
    }

    const ScopedFont font(fonts::Label);

    // Beside the button, the step counts go before anything overlaps.
    if (compact && ready && ImGui::CalcTextSize(caption).x + scaled(kMinTextGap + kStatsButtonWidth) > ImGui::GetContentRegionAvail().x)
    {
        const auto [out, _] = std::format_to_n(caption, sizeof(caption) - 1, "{:.0f}%", static_cast<double>(progress) * 100.0);
        *out = '\0';
    }
    ImGui::TextColored(palette::getColor(palette::Color::Muted), "%s", caption);

    if (compact)
    {
        drawStatsButton(run, color);
        return;
    }

    if (!run.session)
        return;

    const std::string_view complexity = run.session->getAlgorithmComplexity();
    if (complexity.empty())
        return;

    const char* begin  = complexity.data();
    const float needed = ImGui::CalcTextSize(begin, begin + complexity.size()).x + scaled(kMinTextGap);
    if (spaceLeftOnLine() >= needed)
        rightAlignedOnLine(complexity, palette::getColor(palette::Color::TextDim));
}

void drawBody(const Run& run, const RunVisual* visual, const ChartSettings& chart, const ImVec4& color)
{
    const ImVec2 avail  = ImGui::GetContentRegionAvail();
    const bool   beside = statsFitBeside(avail);
    const ImVec2 plot(std::max(scaled(kMinPlotWidth),  beside ? avail.x - scaled(kStatsWidth + kPlotGap) : avail.x),
                      std::max(scaled(kMinPlotHeight), avail.y - scaled(kFooterHeight)));

    const ArrayPlotState plotState{
        .motion = visual ? &visual->motion : nullptr,
        .fade   = visual ? &visual->fade : nullptr,
        .sweepSeconds = visual ? visual->sweepSeconds : 0.0f,
        .reveal = visual ? &visual->reveal : nullptr,
    };

    arrayPlot("##Plot", run.currentData(), plotState,
              { .accentColor = color,
                .view        = chart.view,
                .barWidth    = chart.barGap ? kGappedBarWidth : 1.0,
                .filledLines = chart.filledLines,
                .cellGap     = chart.heatmapGap,
                .downsample  = chart.downsample, }, plot);

    if (beside)
    {
        ImGui::SameLine(0.0f, scaled(kPlotGap));
        drawStatsColumn(run, plot.y);
    }

    drawFooter(run, color, !beside);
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

std::string fittedMetric(const SortStatistics& stats, Metric metric, float width)
{
    std::string text = formatMetric(stats, metric, false);
    if (metricInfo(metric).unit != nullptr || ImGui::CalcTextSize(text.c_str()).x <= width)
        return text;
    return formatShortCount(static_cast<std::uint64_t>(metricValue(stats, metric)));
}

bool statsFitBeside(const ImVec2& body)
{
    return body.x - scaled(kStatsWidth + kPlotGap) >= scaled(kViablePlotWidth)
        && body.y - scaled(kFooterHeight) >= scaled(kViablePlotHeight);
}

void drawRunCard(std::size_t slot, const Run& run, const RunVisual* visual, const ChartSettings& chart,
                 const ImVec2& size)
{
    const ImVec4 color = palette::getSlotColor(slot);

    ImGui::PushID(static_cast<int>(slot));
    {
        const ScopedColor bg    (ImGuiCol_ChildBg, cardBackground(color));
        const ScopedColor border(ImGuiCol_Border,  palette::withAlpha(color, 0.55f));

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, scaled(kCardPaddingX, kCardPaddingY));
        ImGui::BeginChild("Card", size, ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PopStyleVar();

        cornerGlow(ImGui::GetWindowPos(), std::min(size.x, size.y) * 0.9f, ImGui::GetStyle().ChildRounding, color, 0.16f);

        drawHeader(slot, run, visual, color);
        ImGui::Spacing();

        if (run.error != RunError::None)
            drawError(runErrorText(run.error));
        else if (run.session)
            drawBody(run, visual, chart, color);

        ImGui::EndChild();
    }
    ImGui::PopID();
}

float maxUsefulCardHeight(float cardWidth)
{
    const float plotW  = cardWidth - 2.0f * scaled(kCardPaddingX);
    const float chrome = 2.0f * scaled(kCardPaddingY) + scaled(kHeaderHeight) + scaled(kFooterHeight);
    return plotW / kMinPlotAspect + chrome;
}

ImVec2 cardSideChrome()
{
    return scaled(2.0f * kCardPaddingX + kStatsWidth + kPlotGap,
                  2.0f * kCardPaddingY + kHeaderHeight + kFooterHeight);
}

} // namespace Sortly::ui
