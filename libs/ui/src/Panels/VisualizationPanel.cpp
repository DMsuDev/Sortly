// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "VisualizationPanel.hpp"
#include "Sortly/Layout/Distribution.hpp"
#include "Sortly/Layout/LayoutSolver.hpp"
#include "Sortly/Layout/Metrics.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Icons.hpp"
#include "Sortly/Theme/UiTheme.hpp"
#include "Sortly/Widgets/ArrayPlot.hpp"
#include "Sortly/Widgets/RunCard.hpp"
#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Text.hpp"
#include "Sortly/Kit/Scoped.hpp"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace Sortly {

namespace {

namespace palette = ui::palette;

struct LegendItem
{
    const char* label = nullptr;
    ImVec4      color;
};

// Design pixels.
constexpr float kLegendDot     = 5.0f;
constexpr float kLegendTextGap = 8.0f;
constexpr float kLegendItemGap = 22.0f;
constexpr float kScaleWidth    = 64.0f; // The color ramp of the heatmap.

[[nodiscard]] std::array<LegendItem, 4> legendItems()
{
    return {{
        { .label = "Comparing", .color = ui::operationColor(sortrace::OperationType::Compare) },
        { .label = "Swapping",  .color = ui::operationColor(sortrace::OperationType::Swap)    },
        { .label = "Mark",      .color = ui::operationColor(sortrace::OperationType::MarkSet) },
        { .label = "Sorted",    .color = palette::getColor(palette::Color::Success)           },
    }, };
}

/// @param scale Also counts the color scale of the heatmap.
[[nodiscard]] float legendWidth(bool scale)
{
    const ui::ScopedFont font(ui::fonts::Label);
    float width = -ui::scaled(kLegendItemGap);
    for (const LegendItem& item : legendItems())
        width += ui::scaled(kLegendDot * 2.0f + kLegendTextGap + kLegendItemGap) + ImGui::CalcTextSize(item.label).x;
    if (scale)
        width += ui::scaled(kLegendItemGap + kScaleWidth + kLegendTextGap * 2.0f) +
                 ImGui::CalcTextSize("Low").x + ImGui::CalcTextSize("High").x;
    return width;
}

// Which color stands for a low value and which for a high one, after the legend.
void drawColorScale()
{
    const ImVec4& muted = palette::getColor(palette::Color::Muted);
    const float   gap   = ui::scaled(kLegendTextGap);

    ImGui::SameLine(0.0f, ui::scaled(kLegendItemGap));
    ImGui::TextColored(muted, "Low");
    ImGui::SameLine(0.0f, gap);

    const ImVec2 pos    = ImGui::GetCursorScreenPos();
    const float  line   = ImGui::GetTextLineHeight();
    const float  half   = ui::scaled(kScaleWidth) * 0.5f;
    const float  top    = pos.y + line * 0.5f - ui::scaled(kLegendDot);
    const float  bottom = pos.y + line * 0.5f + ui::scaled(kLegendDot);
    const ImU32  low    = palette::getColorU32(palette::Color::HeatLow);
    const ImU32  middle = palette::getColorU32(palette::Color::HeatMid);
    const ImU32  high   = palette::getColorU32(palette::Color::HeatHigh);

    // Two ramps, like heatColor().
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilledMultiColor(ImVec2(pos.x, top), ImVec2(pos.x + half, bottom), low, middle, middle, low);
    dl->AddRectFilledMultiColor(ImVec2(pos.x + half, top), ImVec2(pos.x + half * 2.0f, bottom), middle, high, high, middle);

    ImGui::Dummy(ImVec2(half * 2.0f, line));
    ImGui::SameLine(0.0f, gap);
    ImGui::TextColored(muted, "High");
}

void drawLegend(bool scale)
{
    const auto  items   = legendItems();
    const float dot     = ui::scaled(kLegendDot);
    const float gapText = ui::scaled(kLegendTextGap);
    const float gapItem = ui::scaled(kLegendItemGap);

    ImGui::PushFont(ui::fonts::Label);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        const LegendItem& item = items[i];
        if (i > 0)
            ImGui::SameLine(0.0f, gapItem);

        const ImVec2 pos = ImGui::GetCursorScreenPos();
        const float  h   = ImGui::GetTextLineHeight();
        dl->AddCircleFilled(ImVec2(pos.x + dot, pos.y + h * 0.5f), dot, ImGui::ColorConvertFloat4ToU32(item.color));
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + dot * 2.0f + gapText);
        ImGui::TextColored(palette::getColor(palette::Color::Muted), "%s", item.label);
    }
    if (scale)
        drawColorScale();
    ImGui::PopFont();
}

/// @return True where the heatmap has room to explain its colors after the legend.
[[nodiscard]] bool showsScale(const RunSettings& settings, float width)
{
    return settings.chart.view == ChartView::Heatmap && legendWidth(true) <= width;
}

// Cards per row. Each count has a few candidate arrangements; the one whose plots come out
// closest to a landscape rectangle for the available area wins.
using RowLayout = std::vector<std::size_t>;

const std::vector<RowLayout>& candidateLayouts(std::size_t count)
{
    static const std::vector<RowLayout> one   = { { 1 } };
    static const std::vector<RowLayout> two   = { { 1, 1 }, { 2 } };
    static const std::vector<RowLayout> three = { { 2, 1 }, { 3 } };
    static const std::vector<RowLayout> four  = { { 2, 2 }, { 1, 1, 1, 1 } };
    switch (count)
    {
        case 1:  return one;
        case 2:  return two;
        case 3:  return three;
        default: return four;
    }
}

// Design pixels, except the aspect ratio.
constexpr float kPlotAspect        = 1.7f;
constexpr float kCompactCardHeight = 240.0f; // Of every card of a compact window that shows several.
constexpr float kMinCardHeight     = 220.0f; // Smallest otherwise: below this the plot is clipped.

/// @return What the statistics add to a card of this width, or 0 where the cards show none.
[[nodiscard]] float figuresHeight(float cardWidth, bool figures)
{
    return figures ? ui::cardFiguresHeight(cardWidth) : 0.0f;
}

float layoutScore(const RowLayout& rows, const ImVec2& area, float gapX, float gapY, bool figures)
{
    const float cardH = (area.y - gapY * static_cast<float>(rows.size() - 1)) / static_cast<float>(rows.size());
    float worst = 0.0f;
    for (const std::size_t columns : rows)
    {
        const float cardW = (area.x - gapX * static_cast<float>(columns - 1)) / static_cast<float>(columns);
        const ImVec2 chrome = ui::cardChrome(figuresHeight(cardW, figures));
        const float plotW = cardW - chrome.x;
        const float plotH = cardH - chrome.y;
        if (plotW < ui::scaled(100.0f) || plotH < ui::scaled(70.0f))
            return 1e9f;
        worst = std::max(worst, std::abs(std::log(plotW / plotH / kPlotAspect)));
    }
    return worst;
}

RowLayout chooseRows(std::size_t count, const ImVec2& area, const ImVec2& gap, bool compact, bool figures)
{
    if (compact || !ui::layout::cardsFitInPairs(area.x, ui::scaled(1.0f)))
    {
        const std::size_t perRow = ui::layout::compactCardsPerRow(area.x, count, ui::scaled(1.0f));
        RowLayout rows(count / perRow, perRow);
        if (count % perRow != 0)
            rows.push_back(count % perRow);
        return rows;
    }

    const RowLayout* best = nullptr;
    float bestScore = 0.0f;
    for (const RowLayout& layout : candidateLayouts(count))
    {
        const float score = layoutScore(layout, area, gap.x, gap.y, figures);
        if (!best || score < bestScore)
        {
            best      = &layout;
            bestScore = score;
        }
    }
    return *best;
}

void drawGrid(const RunController& run, const RunVisuals& visuals, const ChartSettings& chart,
              const ImVec2& area, bool compact, bool figures)
{
    const auto runs = run.runs();
    const ImVec2 gap(ui::scaled(ui::layout::kCardGap), ImGui::GetStyle().ItemSpacing.y);
    const RowLayout rows = chooseRows(runs.size(), area, gap, compact, figures);
    // Once for all the cards: each one marks its values against the others.
    const std::vector<RunStats> stats = figures ? runStats(runs) : std::vector<RunStats>{};

    // Cards that would be clipped keep a readable height, and the caller scrolls them.
    const auto  rowCount = static_cast<float>(rows.size());
    const float share    = std::floor((area.y - gap.y * (rowCount - 1.0f)) / rowCount);
    const float cellH    = std::max(share, ui::scaled(kMinCardHeight));

    std::size_t slot = 0;
    for (const std::size_t columns : rows)
    {
        const float cardW = (area.x - gap.x * static_cast<float>(columns - 1)) / static_cast<float>(columns);
        // Compact, one card takes all the room and several share one height, never taller than the
        // room. Otherwise never taller than a landscape plot needs, even with room to spare.
        const float below  = figuresHeight(cardW, figures);
        const float shared = runs.size() == 1 ? area.y : std::min(ui::scaled(kCompactCardHeight) + below, area.y);
        const float cardH  = compact ? shared : std::min(cellH, ui::maxUsefulCardHeight(cardW, below));

        for (std::size_t column = 0; column < columns && slot < runs.size(); ++column, ++slot)
        {
            if (column > 0)
                ImGui::SameLine(0.0f, gap.x);
            const ui::CardFigures card{ .all = stats, .index = slot };
            ui::drawRunCard(runs[slot], visuals.visualFor(runs[slot]), chart, ImVec2(cardW, cardH),
                            figures ? &card : nullptr);
        }
    }
}

} // namespace

void VisualizationPanel::draw(UiContext& ctx)
{
    // Only a frame for the cards: no panel of its own behind them.
    const auto beginBare = [](const char* id, const ImVec2& size, ImGuiWindowFlags flags) {
        const ui::ScopedColor bare(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::BeginChild(id, size, ImGuiChildFlags_None, flags);
    };

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    beginBare("Visualization", ImVec2(ctx.width, ctx.height),
              ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();

    const float width = ImGui::GetContentRegionAvail().x;
    float       legendHeight = 0.0f;
    {
        const ui::ScopedFont font(ui::fonts::Label);
        legendHeight = ImGui::GetTextLineHeight();
    }

    // Only the cards scroll; the legend stays under them.
    const float gridH = std::max(ui::scaled(120.0f),
                                 ImGui::GetContentRegionAvail().y - legendHeight - ImGui::GetStyle().ItemSpacing.y);
    beginBare("##Cards", ImVec2(0.0f, gridH), ImGuiWindowFlags_None);
    if (ctx.run.runs().empty())
        ui::centeredText(ICON_INFO "  Choose the algorithms to compare in Algorithms.",
                         palette::getColor(palette::Color::Muted));
    else
        drawGrid(ctx.run, ctx.visuals, ctx.settings.chart, ImVec2(ImGui::GetContentRegionAvail().x, gridH), ctx.compact,
                 ui::layout::distributionFor(ctx.compact, ctx.state.sidebarOpen).cardFigures);
    ImGui::EndChild();

    const bool scale = showsScale(ctx.settings, width);
    ImGui::SetCursorPosX(std::max((width - legendWidth(scale)) * 0.5f, 0.0f));
    drawLegend(scale);

    // Pressing on the charts puts the floating window away. ImGui says no while something is above them.
    if (ctx.state.section != ui::Section::None && ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) &&
        ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        ctx.state.closeSection();

    ImGui::EndChild();
}

} // namespace Sortly
