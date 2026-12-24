// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "VisualizationPanel.hpp"
#include "Sortly/Layout/LayoutSolver.hpp"
#include "Sortly/Layout/Metrics.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Icons.hpp"
#include "Sortly/Theme/UiTheme.hpp"
#include "Sortly/Widgets/ArrayPlot.hpp"
#include "Sortly/Widgets/ChartControls.hpp"
#include "Sortly/Widgets/PlaybackBar.hpp"
#include "Sortly/Widgets/RunCard.hpp"
#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Text.hpp"
#include "Sortly/Kit/Scoped.hpp"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <string>
#include <vector>

namespace Sortly {

namespace {

namespace palette = ui::palette;

void drawHeader(const RunController& run, RunSettings& settings)
{
    const auto runs = run.runs();
    const bool compare = runs.size() > 1;

    ImGui::PushFont(ui::fonts::Heading);
    const float titleHeight = ImGui::GetTextLineHeight();
    const std::string title = compare
        ? std::format("{}  Comparing {} algorithms", ICON_COMPARE, runs.size())
        : std::format("{}  Sorting visualization", ICON_CHART);
    ImGui::TextUnformatted(title.c_str());
    ImGui::PopFont();

    // The views are named when there is room for that beside the title.
    ImGui::SameLine();
    const float right    = ImGui::GetContentRegionMax().x;
    const bool  labelled = ImGui::GetCursorPosX() + ui::chartControlsWidth(true) <= right;
    ImGui::SetCursorPosX(right - ui::chartControlsWidth(labelled));
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - (ui::compactButtonHeight() - titleHeight) * 0.5f);
    ui::drawChartControls(settings.chart, settings.elementCount, labelled);

    std::size_t dataAmount = 0;
    for (const Run& entry : runs)
    {
        if (entry.session)
        {
            dataAmount = entry.currentData().size();
            break;
        }
    }

    ImGui::PushFont(ui::fonts::Label);
    if (compare && dataAmount > 0)
        ImGui::TextDisabled("Every algorithm sorts the same %zu values.", dataAmount);
    else
        ImGui::TextDisabled("Watch how values move as the algorithm processes the dataset.");
    ImGui::PopFont();
}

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
constexpr float kPlotAspect     = 1.7f;
constexpr float kSoloCardHeight = 300.0f; // Smallest a card gets with a compact row to itself.
constexpr float kMinCardHeight  = 220.0f; // Smallest otherwise: below this the plot is clipped.
constexpr float kStripMaxWidth  = 560.0f;
constexpr float kStripMinWidth  = 360.0f; // Narrower than this, the legend does not share the row.
constexpr float kLegendSpace    = 16.0f;  // Between the playback buttons and the legend.
constexpr float kStripWithOptionsMinWidth = 300.0f; // Narrower, the chart controls get their own row.

float layoutScore(const RowLayout& rows, const ImVec2& area, float gapX, float gapY)
{
    const float cardH = (area.y - gapY * static_cast<float>(rows.size() - 1)) / static_cast<float>(rows.size());
    float worst = 0.0f;
    const ImVec2 chrome = ui::cardSideChrome();
    for (const std::size_t columns : rows)
    {
        const float cardW = (area.x - gapX * static_cast<float>(columns - 1)) / static_cast<float>(columns);
        const float plotW = cardW - chrome.x;
        const float plotH = cardH - chrome.y;
        if (plotW < ui::scaled(100.0f) || plotH < ui::scaled(70.0f))
            return 1e9f;
        worst = std::max(worst, std::abs(std::log(plotW / plotH / kPlotAspect)));
    }
    return worst;
}

RowLayout chooseRows(std::size_t count, const ImVec2& area, const ImVec2& gap, bool compact)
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
        const float score = layoutScore(layout, area, gap.x, gap.y);
        if (!best || score < bestScore)
        {
            best      = &layout;
            bestScore = score;
        }
    }
    return *best;
}

void drawGrid(const RunController& run, const RunVisuals& visuals, const ChartSettings& chart,
              const ImVec2& area, bool compact)
{
    const auto runs = run.runs();
    const ImVec2 gap(ui::scaled(ui::layout::kCardGap), ImGui::GetStyle().ItemSpacing.y);
    const RowLayout rows = chooseRows(runs.size(), area, gap, compact);

    // Cards that would be clipped keep a readable height, and the caller scrolls them.
    const auto  rowCount = static_cast<float>(rows.size());
    const float share    = std::floor((area.y - gap.y * (rowCount - 1.0f)) / rowCount);
    const float cellH    = std::max(share, ui::scaled(compact && rows.front() == 1 ? kSoloCardHeight : kMinCardHeight));

    std::size_t slot = 0;
    for (const std::size_t columns : rows)
    {
        const float cardW = (area.x - gap.x * static_cast<float>(columns - 1)) / static_cast<float>(columns);
        // Never taller than a landscape plot needs, even when the area has room to spare.
        const float cardH = std::min(cellH, ui::maxUsefulCardHeight(cardW));

        for (std::size_t column = 0; column < columns && slot < runs.size(); ++column, ++slot)
        {
            if (column > 0)
                ImGui::SameLine(0.0f, gap.x);
            ui::drawRunCard(slot, runs[slot], visuals.visualFor(runs[slot]), chart, ImVec2(cardW, cardH));
        }
    }
}

// The playback buttons, with the legend beside them when both fit, and the chart controls at the end of
// the row. Returns whether the legend fit.
bool drawToolbar(UiContext& ctx)
{
    const float avail  = ImGui::GetContentRegionAvail().x;
    const float gap    = ImGui::GetStyle().ItemSpacing.x;
    float       legend = legendWidth(false);

    // The views are named if the legend still fits, or if the controls end up on a row of their own.
    bool labelled = avail - ui::chartControlsWidth(true) - gap - legend - ui::scaled(kLegendSpace) >=
                    ui::scaled(kStripMinWidth);
    const bool inRow = labelled ||
                       avail - ui::chartControlsWidth(false) - gap >= ui::scaled(kStripWithOptionsMinWidth);
    if (!inRow)
        labelled = ui::chartControlsWidth(true) <= avail;

    const float controls = ui::chartControlsWidth(labelled);
    const float room     = inRow ? avail - controls - gap : avail;

    if (!inRow)
    {
        const ImVec2 row = ImGui::GetCursorScreenPos();
        ImGui::SetCursorScreenPos(ImVec2(row.x + (avail - controls) * 0.5f, row.y));
        ui::drawChartControls(ctx.settings.chart, ctx.settings.elementCount, labelled);
        ImGui::SetCursorScreenPos(ImVec2(row.x, ImGui::GetCursorScreenPos().y));
    }

    // The color scale goes beside the buttons only if the legend can keep its place with it.
    const bool scale = ctx.settings.chart.view == ChartView::Heatmap &&
                       room - legendWidth(true) - ui::scaled(kLegendSpace) >= ui::scaled(kStripMinWidth);
    if (scale)
        legend = legendWidth(true);

    const ImVec2 start  = ImGui::GetCursorScreenPos();
    const float  beside = room - legend - ui::scaled(kLegendSpace);
    const bool   shared = beside >= ui::scaled(kStripMinWidth);
    const float  width  = std::min(shared ? beside : room, ui::scaled(kStripMaxWidth));

    if (!shared)
        ImGui::SetCursorScreenPos(ImVec2(start.x + (room - width) * 0.5f, start.y));
    ui::drawPlaybackStrip(ctx.run, ctx.settings, ctx.state, width);
    const float top    = ImGui::GetItemRectMin().y;
    const float bottom = ImGui::GetItemRectMax().y;
    const float after  = ImGui::GetCursorScreenPos().y;

    if (shared)
    {
        const ui::ScopedFont font(ui::fonts::Label);
        ImGui::SetCursorScreenPos(ImVec2(start.x + room - legend, (top + bottom - ImGui::GetTextLineHeight()) * 0.5f));
        drawLegend(scale);
    }
    if (inRow)
    {
        ImGui::SetCursorScreenPos(ImVec2(start.x + avail - controls, top));
        ui::drawChartControls(ctx.settings.chart, ctx.settings.elementCount, labelled);
    }
    ImGui::SetCursorScreenPos(ImVec2(start.x, shared ? bottom : after));
    ImGui::Spacing();
    return shared;
}

} // namespace

void VisualizationPanel::draw(UiContext& ctx)
{
    // Short of room or in preview, the title goes and the charts get its space.
    const bool focused = ctx.compact || ctx.state.preview;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                        focused ? ui::scaled(14.0f, 12.0f) : ui::scaled(22.0f, 18.0f));
    ImGui::BeginChild("Visualization", ImVec2(ctx.width, ctx.height),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();

    if (!focused)
    {
        drawHeader(ctx.run, ctx.settings);
        ImGui::Spacing();
    }

    if (ctx.run.runs().empty())
    {
        ui::centeredText(ICON_INFO "  Choose the algorithms to compare in the side panel.", palette::getColor(palette::Color::TextDim));
    }
    else
    {
        // The settings column holds the playback buttons; without it they go above the cards.
        const bool legendOnTop = focused && drawToolbar(ctx);

        const float legendH = legendOnTop ? 0.0f : ui::scaled(34.0f);
        const float gridH   = std::max(ui::scaled(120.0f), ImGui::GetContentRegionAvail().y - legendH);

        // Only the cards scroll: the playback buttons and the legend stay put.
        ImGui::BeginChild("##Cards", ImVec2(0.0f, gridH));
        drawGrid(ctx.run, ctx.visuals, ctx.settings.chart, ImVec2(ImGui::GetContentRegionAvail().x, gridH), ctx.compact);
        ImGui::EndChild();

        if (!legendOnTop)
        {
            ImGui::Spacing();
            const float avail  = ImGui::GetContentRegionAvail().x;
            const bool  scale  = ctx.settings.chart.view == ChartView::Heatmap && legendWidth(true) <= avail;
            const float offset = (avail - legendWidth(scale)) * 0.5f;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(offset, 0.0f));
            drawLegend(scale);
        }
    }

    ImGui::EndChild();
}

} // namespace Sortly
