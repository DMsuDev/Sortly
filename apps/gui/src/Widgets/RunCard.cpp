// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Gui/Widgets/RunCard.hpp"
#include "Sortly/Gui/Widgets/ArrayPlot.hpp"
#include "Sortly/Gui/Widgets/UiKit.hpp"

#include "Sortly/Gui/Theme/Palette.hpp"
#include "Sortly/Gui/Theme/UiTheme.hpp"

#include "Sortly/Gui/Icons.hpp"
#include "Sortly/Gui/Model/Metric.hpp"
#include "Sortly/Gui/Scaling.hpp"
#include "Sortly/Gui/SortTypes.hpp"

#include <imgui.h>

#include <algorithm>
#include <cmath>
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
constexpr float kInlineStatsHeight = 40.0f;
constexpr float kInlineMinCell     = 84.0f;
constexpr float kMinPlotWidth      = 80.0f;
constexpr float kMinPlotHeight     = 60.0f;
constexpr float kViablePlotWidth   = 200.0f;
constexpr float kViablePlotHeight  = 110.0f;
constexpr float kIdealPlotAspect   = 1.7f;
constexpr float kMinPlotAspect     = 1.35f;
constexpr float kInfoButtonSize    = 20.0f;
constexpr float kStatsPopupWidth   = 200.0f;
constexpr float kMinTextGap        = 8.0f;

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

void drawHeader(std::size_t slot, const Run& run, const RunVisual* visual, const ImVec4& color)
{
    const StateTag state = stateOf(run, visual);

    char title[64];
    const auto [out, _] = std::format_to_n(title, sizeof(title) - 1, "{}. {}", slot + 1, sortrace::toString(run.type));
    *out = '\0';

    {
        const ScopedFont font(fonts::Heading);
        const float  titleHeight = ImGui::GetTextLineHeight();
        const float  dot         = scaled(10.0f);
        const ImVec2 pos         = ImGui::GetCursorScreenPos();

        ImGui::GetWindowDrawList()->AddRectFilled(
            ImVec2(pos.x, pos.y + (titleHeight - dot) * 0.5f),
            ImVec2(pos.x + dot, pos.y + (titleHeight + dot) * 0.5f),
            toU32(color), scaled(2.0f));

        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + dot + scaled(8.0f));
        ImGui::TextUnformatted(title);
    }

    ImGui::SameLine(ImGui::GetContentRegionMax().x - pillWidth(state.label));
    pill(state.label, state.color);
}

// ---------------------------------------------------------------------------
// Responsive body
// ---------------------------------------------------------------------------

enum class StatsLayout { Side, Inline, Compact };

struct BodyLayout
{
    StatsLayout stats{};
    ImVec2      plot{ 0.0f, 0.0f };
};

[[nodiscard]] BodyLayout chooseLayout(const ImVec2& avail)
{
    const float inlineH = scaled(kInlineStatsHeight) + ImGui::GetStyle().ItemSpacing.y;

    const ImVec2 side(std::max(scaled(kMinPlotWidth),  avail.x - scaled(kStatsWidth) - scaled(kPlotGap)),
                      std::max(scaled(kMinPlotHeight), avail.y - scaled(kFooterHeight)));
    const ImVec2 below(std::max(scaled(kMinPlotWidth),  avail.x),
                       std::max(scaled(kMinPlotHeight), avail.y - scaled(kFooterHeight) - inlineH));

    const auto viable   = [](const ImVec2& p) { return p.x >= scaled(kViablePlotWidth) && p.y >= scaled(kViablePlotHeight); };
    const auto distance = [](const ImVec2& p) { return std::abs(std::log(p.x / p.y / kIdealPlotAspect)); };

    const bool sideOk  = viable(side);
    const bool belowOk = viable(below);

    if (sideOk && (!belowOk || distance(side) <= distance(below)))
        return { .stats = StatsLayout::Side, .plot = side };
    if (belowOk)
        return { .stats = StatsLayout::Inline, .plot = below };

    return {
        .stats = StatsLayout::Compact,
        .plot  = ImVec2(std::max(scaled(kMinPlotWidth),  avail.x),
                        std::max(scaled(kMinPlotHeight), avail.y - scaled(kFooterHeight)))
    };
}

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

        drawStatRow(metricShortLabel(metric), metricText(run, metric));
    }
    ImGui::PopStyleVar();

    ImGui::EndChild();
}

void drawStatsInline(const Run& run)
{
    const float width   = ImGui::GetContentRegionAvail().x;
    const auto  columns = std::clamp<std::size_t>(static_cast<std::size_t>(width / scaled(kInlineMinCell)), 1uz, kMetrics.size());
    const float cellW   = width / static_cast<float>(columns);

    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImDrawList*  dl     = ImGui::GetWindowDrawList();

    for (std::size_t i = 0uz; i < columns; ++i)
    {
        const Metric      metric = kMetrics[i];
        const std::string value  = metricText(run, metric);
        const float       x      = origin.x + cellW * static_cast<float>(i);

        float captionH = 0.0f;
        {
            const ScopedFont font(fonts::Label);
            dl->AddText(ImVec2(x, origin.y), palette::getColorU32(palette::Color::Muted), metricShortLabel(metric));
            captionH = ImGui::GetTextLineHeight();
        }

        {
            const ScopedFont font(fonts::Body);
            dl->AddText(ImVec2(x, origin.y + captionH), palette::getColorU32(palette::Color::TextBright), value.c_str());
        }
    }

    ImGui::Dummy(ImVec2(width, scaled(kInlineStatsHeight)));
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
    const float size = scaled(kInfoButtonSize);

    ImGui::SameLine(ImGui::GetContentRegionMax().x - size);

    bool clicked = false;
    {
        const ScopedColor bg    (ImGuiCol_Button,        ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        const ScopedColor hover (ImGuiCol_ButtonHovered, palette::withAlpha(color, 0.18f));
        const ScopedColor active(ImGuiCol_ButtonActive,  palette::withAlpha(color, 0.30f));
        const ScopedColor text  (ImGuiCol_Text,          color);
        const ScopedFont  font  (fonts::Label);

        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
        clicked = ImGui::Button(ICON_INFO "##StatsButton", ImVec2(size, size));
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

void drawBody(const Run& run, const RunVisual* visual, const ImVec4& color)
{
    const BodyLayout layout = chooseLayout(ImGui::GetContentRegionAvail());

    const ArrayPlotState plotState{
        .playback  = run.ready() ? &run.playback : nullptr,
        .motion    = visual ? &visual->motion : nullptr,
        .settledAt = visual ? std::span<const std::size_t>(visual->settledAt) : std::span<const std::size_t>{},
        .sweep     = visual ? visual->sweepProgress() : 1.0f
    };

    arrayPlot("##Plot", run.currentData(), plotState, { .accentColor = color }, layout.plot);

    switch (layout.stats)
    {
        case StatsLayout::Side:
            ImGui::SameLine(0.0f, scaled(kPlotGap));
            drawStatsColumn(run, layout.plot.y);
            break;
        case StatsLayout::Inline:
            drawStatsInline(run);
            break;
        case StatsLayout::Compact:
            break;
    }

    drawFooter(run, color, layout.stats == StatsLayout::Compact);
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

void drawRunCard(std::size_t slot, const Run& run, const RunVisual* visual, const ImVec2& size)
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
            drawBody(run, visual, color);

        ImGui::EndChild();
    }
    ImGui::PopID();
}

float maxUsefulCardHeight(float cardWidth)
{
    const float plotW  = cardWidth - 2.0f * scaled(kCardPaddingX);
    const float chrome = 2.0f * scaled(kCardPaddingY) + scaled(kHeaderHeight) + scaled(kFooterHeight) + scaled(kInlineStatsHeight);
    return plotW / kMinPlotAspect + chrome;
}

ImVec2 cardSideChrome()
{
    return scaled(2.0f * kCardPaddingX + kStatsWidth + kPlotGap,
                  2.0f * kCardPaddingY + kHeaderHeight + kFooterHeight);
}

} // namespace Sortly::ui
