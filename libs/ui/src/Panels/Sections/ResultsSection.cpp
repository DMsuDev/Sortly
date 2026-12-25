// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sections.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/Overlay.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Kit/Text.hpp"
#include "Sortly/Model/Format.hpp"
#include "Sortly/Model/RunComparison.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>

#include <algorithm>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Sortly {

std::string fittedMetric(const SortStatistics& stats, Metric metric, float width)
{
    std::string text = ui::formatMetric(stats, metric, false);
    if (metricInfo(metric).unit != nullptr || ImGui::CalcTextSize(text.c_str()).x <= width)
        return text;
    return ui::formatShortCount(static_cast<std::uint64_t>(metricValue(stats, metric)));
}

namespace sections {

namespace {

namespace palette = ui::palette;

// Design pixels, except opacities.
constexpr float kColumnGap    = 6.0f;
constexpr float kCellInset    = 6.0f; // Room for the mark around a best value.
constexpr float kRowGap       = 5.0f;
constexpr float kBarHeight    = 4.0f;
constexpr float kNameBar      = 3.0f;
constexpr float kCardPadding  = 12.0f;
constexpr float kLineGap      = 3.0f;
constexpr float kCardRounding = 10.0f;
constexpr float kMarkRounding = 5.0f;
constexpr float kCardTint     = 0.14f;
constexpr float kCardOutline  = 0.45f;
constexpr float kMarkTint     = 0.16f;

// "Bubble Sort" -> "Bubble": the columns are too narrow for the suffix.
[[nodiscard]] std::string shortName(const Run& run)
{
    std::string_view     name   = sortrace::toString(run.type);
    constexpr std::string_view suffix = " Sort";
    if (name.ends_with(suffix))
        name.remove_suffix(suffix.size());
    return std::string(name);
}

/// One column for each algorithm, shared by the names and every metric.
struct Columns
{
    float left;
    float width;
    float step;

    [[nodiscard]] float at(std::size_t index) const { return left + step * static_cast<float>(index); }
};

[[nodiscard]] Columns columnsFor(std::size_t count)
{
    const float gap   = ui::scaled(kColumnGap);
    const float width = (ImGui::GetContentRegionAvail().x - gap * static_cast<float>(count - 1)) /
                        static_cast<float>(count);
    return { .left = ImGui::GetCursorScreenPos().x, .width = width, .step = width + gap };
}

/// Text at @p position that never runs into the next column.
void cellText(const ImVec2& position, float width, const ImVec4& color, const std::string& text)
{
    ImGui::PushClipRect(position, ImVec2(position.x + width, position.y + ImGui::GetTextLineHeight()), true);
    ImGui::SetCursorScreenPos(position);
    ImGui::TextColored(color, "%s", text.c_str());
    ImGui::PopClipRect();
}

// The winner in a card of its color.
void drawWinner(std::span<const Run> runs, std::span<const RunStats> stats)
{
    const auto winner = findWinner(stats);
    if (!winner)
        return;

    const ImVec4 color = winner->tie ? palette::getColor(palette::Color::Muted)
                                     : palette::getSlotColor(runs[winner->index].color);
    float title  = 0.0f;
    float detail = 0.0f;
    {
        const ui::ScopedFont font(ui::fonts::Heading);
        title = ImGui::GetTextLineHeight();
    }
    {
        const ui::ScopedFont font(ui::fonts::Label);
        detail = ImGui::GetTextLineHeight();
    }

    const float  padding = ui::scaled(kCardPadding);
    const float  leading = ui::scaled(kLineGap);
    const ImVec2 min     = ImGui::GetCursorScreenPos();
    const ImVec2 size(ImGui::GetContentRegionAvail().x, padding * 2.0f + title + leading + detail);
    const ImVec2 max(min.x + size.x, min.y + size.y);
    ImDrawList&  list = *ImGui::GetWindowDrawList();
    list.AddRectFilled(min, max, ui::toU32(palette::withAlpha(color, kCardTint)), ui::scaled(kCardRounding));
    list.AddRect(min, max, ui::toU32(palette::withAlpha(color, kCardOutline)), ui::scaled(kCardRounding));

    // The trophy in the middle of the card; the name and what it won beside it.
    float textLeft = 0.0f;
    {
        const ui::ScopedFont font(ui::fonts::Title);
        ImGui::SetCursorScreenPos(ImVec2(min.x + padding, min.y + (size.y - ImGui::GetTextLineHeight()) * 0.5f));
        ImGui::TextColored(palette::getColor(palette::Color::Warning), "%s", ICON_TROPHY);
        textLeft = ImGui::GetItemRectMax().x + padding;
    }
    {
        const ui::ScopedFont font(ui::fonts::Heading);
        ImGui::SetCursorScreenPos(ImVec2(textLeft, min.y + padding));
        const std::string name = winner->tie ? "Tie for first place"
                                             : std::string(sortrace::toString(runs[winner->index].type));
        ImGui::TextUnformatted(name.c_str());
    }
    {
        const ui::ScopedFont font(ui::fonts::Label);
        ImGui::SetCursorScreenPos(ImVec2(textLeft, min.y + padding + title + leading));
        ImGui::TextColored(palette::getColor(palette::Color::Muted), "Best in %zu of %zu metrics",
                           winner->wins.size(), kMetrics.size());
    }

    ImGui::SetCursorScreenPos(min);
    ImGui::Dummy(size);
    ImGui::Spacing();
}

// Each algorithm is named once, over its column, with its color under the name.
void drawNames(std::span<const Run> runs)
{
    const ui::ScopedFont font(ui::fonts::Label);
    const Columns columns = columnsFor(runs.size());
    const float   inset   = ui::scaled(kCellInset);
    const float   y       = ImGui::GetCursorScreenPos().y;
    const float   height  = ImGui::GetTextLineHeight() + ui::scaled(kNameBar + kRowGap);

    for (std::size_t i = 0; i < runs.size(); ++i)
    {
        const float x = columns.at(i);
        cellText(ImVec2(x + inset, y), columns.width - inset, palette::getColor(palette::Color::TextBright),
                 shortName(runs[i]));
        const float under = y + height - ui::scaled(kNameBar);
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(x + inset, under), ImVec2(x + columns.width, y + height),
                                                  ui::toU32(palette::getSlotColor(runs[i].color)),
                                                  ui::scaled(kNameBar) * 0.5f);
        ImGui::SetCursorScreenPos(ImVec2(x, y));
        ImGui::Dummy(ImVec2(columns.width, height));
        if (ImGui::IsItemHovered())
            ui::setTooltip("%.*s", static_cast<int>(sortrace::toString(runs[i].type).size()),
                           sortrace::toString(runs[i].type).data());
    }
    ImGui::SetCursorScreenPos(ImVec2(columns.left, y));
    ImGui::Dummy(ImVec2(0.0f, height));
}

// A value for each algorithm, and under it a bar as long as the value next to the largest one.
void drawMetric(std::span<const Run> runs, std::span<const RunStats> stats, Metric metric)
{
    ImGui::Separator();
    {
        const ui::ScopedFont font(ui::fonts::Label);
        ImGui::TextColored(palette::getColor(palette::Color::Muted), "%s", metricLabel(metric));
    }

    double largest = 0.0;
    for (const RunStats& stat : stats)
        if (stat)
            largest = std::max(largest, metricValue(*stat, metric));

    const Columns columns = columnsFor(runs.size());
    const float   inset   = ui::scaled(kCellInset);
    const float   space   = columns.width - inset;
    const float   y       = ImGui::GetCursorScreenPos().y;
    const float   line    = ImGui::GetTextLineHeight();
    // Alone, a value is not longer or better than anything.
    const bool    compare = runs.size() > 1;
    const float   height  = line + (compare ? ui::scaled(kBarHeight + kRowGap) : 0.0f);

    for (std::size_t i = 0; i < runs.size(); ++i)
    {
        const float  x = columns.at(i) + inset;
        const RunStats& stat = stats[i];
        if (!stat)
        {
            cellText(ImVec2(x, y), space, palette::getColor(palette::Color::TextDim), "-");
            continue;
        }

        ImDrawList&       list = *ImGui::GetWindowDrawList();
        const bool        best = compare && isBest(stats, i, metric);
        const std::string text = fittedMetric(*stat, metric, space);
        if (best) // A shape as well as a color.
        {
            const float width = std::min(ImGui::CalcTextSize(text.c_str()).x, space);
            list.AddRectFilled(ImVec2(x - inset, y - 1.0f), ImVec2(x + width + inset, y + line + 1.0f),
                               ui::toU32(palette::withAlpha(palette::getColor(palette::Color::Success), kMarkTint)),
                               ui::scaled(kMarkRounding));
        }
        cellText(ImVec2(x, y), space,
                 palette::getColor(best ? palette::Color::Success : palette::Color::TextBright), text);
        const std::string full = ui::formatMetric(*stat, metric, false);
        if (text != full && ImGui::IsItemHovered())
            ui::setTooltip("%s", full.c_str());

        if (compare && largest > 0.0)
        {
            const float length = std::max(space * static_cast<float>(metricValue(*stat, metric) / largest),
                                          ui::scaled(kBarHeight));
            const float top = y + line + ui::scaled(kRowGap);
            list.AddRectFilled(ImVec2(x, top), ImVec2(x + length, top + ui::scaled(kBarHeight)),
                               ui::toU32(palette::getSlotColor(runs[i].color)), ui::scaled(kBarHeight) * 0.5f);
        }
    }
    ImGui::SetCursorScreenPos(ImVec2(columns.left, y));
    ImGui::Dummy(ImVec2(0.0f, height));
}

} // namespace

void results(UiContext& ctx)
{
    const auto runs = ctx.run.runs();
    if (runs.empty())
    {
        ImGui::TextDisabled("No active run.");
        return;
    }
    if (ctx.run.computing())
    {
        ImGui::TextColored(palette::getColor(palette::Color::Muted), "Computing...");
        return;
    }

    std::vector<RunStats> stats;
    stats.reserve(runs.size());
    for (const Run& run : runs)
        stats.push_back(run.ready() ? RunStats(run.session->getStatistics()) : std::nullopt);

    drawWinner(runs, stats);
    drawNames(runs);
    for (const Metric metric : kMetrics)
        drawMetric(runs, stats, metric);
}

} // namespace sections

} // namespace Sortly
