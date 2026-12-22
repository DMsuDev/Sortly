// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "VisualizationPanel.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Icons.hpp"
#include "Sortly/Theme/UiTheme.hpp"
#include "Sortly/Widgets/ArrayPlot.hpp"
#include "Sortly/Widgets/PlaybackBar.hpp"
#include "Sortly/Widgets/RunCard.hpp"
#include "Sortly/Kit/Text.hpp"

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

void drawHeader(const RunController& run)
{
    const auto runs = run.runs();
    const bool compare = runs.size() > 1;

    ImGui::PushFont(ui::fonts::Heading);
    const std::string title = compare
        ? std::format("{}  Comparing {} algorithms", ICON_COMPARE, runs.size())
        : std::format("{}  Sorting visualization", ICON_CHART);
    ImGui::TextUnformatted(title.c_str());
    ImGui::PopFont();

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

void drawLegend()
{
    struct Item
    {
        const char* label = nullptr;
        ImVec4      color;
    };
    const std::array<Item, 4> items = {{
        { .label = "Comparing", .color = ui::operationColor(sortrace::OperationType::Compare) },
        { .label = "Swapping",  .color = ui::operationColor(sortrace::OperationType::Swap)    },
        { .label = "Mark",      .color = ui::operationColor(sortrace::OperationType::MarkSet) },
        { .label = "Sorted",    .color = palette::getColor(palette::Color::Success)           },
    }};

    const float dot     = ui::scaled(5.0f);
    const float gapText = ui::scaled(8.0f);
    const float gapItem = ui::scaled(22.0f);

    ImGui::PushFont(ui::fonts::Label);
    float total = 0.0f;
    for (const Item& item : items)
        total += dot * 2.0f + gapText + ImGui::CalcTextSize(item.label).x + gapItem;
    total -= gapItem;

    const float offset = (ImGui::GetContentRegionAvail().x - total) * 0.5f;
    if (offset > 0.0f)
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offset);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        const Item& item = items[i];
        if (i > 0)
            ImGui::SameLine(0.0f, gapItem);

        const ImVec2 pos = ImGui::GetCursorScreenPos();
        const float  h   = ImGui::GetTextLineHeight();
        dl->AddCircleFilled(ImVec2(pos.x + dot, pos.y + h * 0.5f), dot, ImGui::ColorConvertFloat4ToU32(item.color));
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + dot * 2.0f + gapText);
        ImGui::TextColored(palette::getColor(palette::Color::Muted), "%s", item.label);
    }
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

constexpr float kPlotAspect        = 1.7f;
constexpr float kCompactCardHeight = 300.0f; // Smallest a card gets in the one-column view.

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

void drawGrid(const RunController& run, const RunVisuals& visuals, const ImVec2& area)
{
    const auto runs = run.runs();

    const float gapX = ui::scaled(12.0f);
    const float gapY = ImGui::GetStyle().ItemSpacing.y;

    const RowLayout* best = nullptr;
    float bestScore = 0.0f;
    for (const RowLayout& layout : candidateLayouts(runs.size()))
    {
        const float score = layoutScore(layout, area, gapX, gapY);
        if (!best || score < bestScore)
        {
            best      = &layout;
            bestScore = score;
        }
    }

    const std::size_t rowCount = best->size();
    const float cellH = (area.y - gapY * static_cast<float>(rowCount - 1)) / static_cast<float>(rowCount);

    std::size_t slot = 0;
    for (const std::size_t columns : *best)
    {
        const float cardW = (area.x - gapX * static_cast<float>(columns - 1)) / static_cast<float>(columns);
        // Never taller than a landscape plot needs, even when the area has room to spare.
        const float cardH = std::min(cellH, ui::maxUsefulCardHeight(cardW));

        for (std::size_t column = 0; column < columns && slot < runs.size(); ++column, ++slot)
        {
            if (column > 0)
                ImGui::SameLine(0.0f, gapX);
            ui::drawRunCard(slot, runs[slot], visuals.visualFor(runs[slot]), ImVec2(cardW, cardH));
        }
    }
}

// One card per row, tall enough to read; the caller scrolls what does not fit.
void drawColumn(const RunController& run, const RunVisuals& visuals, float height)
{
    const auto  runs  = run.runs();
    const auto  count = static_cast<float>(runs.size());
    const float width = ImGui::GetContentRegionAvail().x;
    const float share = (height - ImGui::GetStyle().ItemSpacing.y * (count - 1.0f)) / count;
    const float cardH = std::min(std::max(share, ui::scaled(kCompactCardHeight)), ui::maxUsefulCardHeight(width));

    for (std::size_t slot = 0; slot < runs.size(); ++slot)
        ui::drawRunCard(slot, runs[slot], visuals.visualFor(runs[slot]), ImVec2(width, cardH));
}

} // namespace

void VisualizationPanel::draw(UiContext& ctx)
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                        ctx.compact ? ui::scaled(14.0f, 12.0f) : ui::scaled(22.0f, 18.0f));
    ImGui::BeginChild("Visualization", ImVec2(ctx.width, ctx.height),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();

    drawHeader(ctx.run);
    ImGui::Spacing();

    if (ctx.run.runs().empty())
    {
        ui::centeredText(ICON_INFO "  Choose the algorithms to compare in the side panel.", palette::getColor(palette::Color::TextDim));
    }
    else
    {
        // The settings column holds the playback buttons; without it they go above the cards.
        if (ctx.state.preview || ctx.compact)
        {
            ui::drawPlaybackStrip(ctx.run, ctx.settings, ctx.state);
            ImGui::Spacing();
        }

        const float legendH = ui::scaled(34.0f);
        const ImVec2 avail  = ImGui::GetContentRegionAvail();
        const float  gridH = std::max(ui::scaled(120.0f), avail.y - legendH);
        if (ctx.compact)
        {
            // Only the cards scroll: the title, the playback buttons and the legend stay put.
            ImGui::BeginChild("##Cards", ImVec2(0.0f, gridH));
            drawColumn(ctx.run, ctx.visuals, gridH);
            ImGui::EndChild();
        }
        else
        {
            drawGrid(ctx.run, ctx.visuals, ImVec2(avail.x, gridH));
        }

        ImGui::Spacing();
        drawLegend();
    }

    ImGui::EndChild();
}

} // namespace Sortly
