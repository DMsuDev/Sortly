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

// Design pixels.
constexpr float kNameWidth  = 84.0f;
constexpr float kValueWidth = 84.0f;
constexpr float kBarGap     = 8.0f;
constexpr float kBarHeight  = 6.0f;

// "Bubble Sort" -> "Bubble": the column of names is too narrow for the suffix.
[[nodiscard]] std::string shortName(const Run& run)
{
    std::string_view     name   = sortrace::toString(run.type);
    constexpr std::string_view suffix = " Sort";
    if (name.ends_with(suffix))
        name.remove_suffix(suffix.size());
    return std::string(name);
}

void drawWinner(std::span<const Run> runs, std::span<const RunStats> stats)
{
    const auto winner = findWinner(stats);
    if (!winner)
        return;

    {
        const ui::ScopedFont font(ui::fonts::Heading);
        ImGui::TextColored(palette::getColor(palette::Color::Warning), "%s", ICON_TROPHY);
        ImGui::SameLine(0.0f, ui::scaled(kBarGap));
        if (winner->tie)
        {
            ImGui::TextUnformatted("Tie for first place");
        }
        else
        {
            const std::string name(sortrace::toString(runs[winner->index].type));
            ImGui::TextColored(palette::getSlotColor(runs[winner->index].color), "%s", name.c_str());
        }
    }
    const ui::ScopedFont font(ui::fonts::Label);
    ImGui::TextColored(palette::getColor(palette::Color::Muted), "Best in %zu of %zu metrics", winner->wins.size(),
                       kMetrics.size());
    ImGui::Spacing();
}

// Name, a bar as long as the value next to the largest one, and the value.
void drawRow(const Run& run, const RunStats& stat, Metric metric, double largest, bool best)
{
    const ImVec2 at    = ImGui::GetCursorScreenPos();
    const float  width = ImGui::GetContentRegionAvail().x;
    ImGui::TextColored(palette::getColor(palette::Color::Muted), "%s", shortName(run).c_str());

    if (!stat)
    {
        ui::rightAlignedOnLine("-", palette::getColor(palette::Color::TextDim));
        return;
    }

    const float area = std::max(width - ui::scaled(kNameWidth + kValueWidth + kBarGap), 1.0f);
    const float bar  = largest > 0.0 ? area * static_cast<float>(metricValue(*stat, metric) / largest) : 0.0f;
    const float middle = at.y + ImGui::GetTextLineHeight() * 0.5f;
    const float half   = ui::scaled(kBarHeight) * 0.5f;
    const float left   = at.x + ui::scaled(kNameWidth);
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(left, middle - half),
                                              ImVec2(left + std::max(bar, ui::scaled(2.0f)), middle + half),
                                              ui::toU32(palette::getSlotColor(run.color)), half);

    const std::string text = fittedMetric(*stat, metric, ui::scaled(kValueWidth));
    ui::rightAlignedOnLine(text, palette::getColor(best ? palette::Color::Success : palette::Color::TextBright));
    const std::string full = ui::formatMetric(*stat, metric, false);
    if (text != full && ImGui::IsItemHovered())
        ui::setTooltip("%s", full.c_str());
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

    const ui::ScopedFont font(ui::fonts::Label);
    for (const Metric metric : kMetrics)
    {
        ImGui::TextColored(palette::getColor(palette::Color::TextDim), "%s", metricLabel(metric));

        double largest = 0.0;
        for (const RunStats& stat : stats)
            if (stat)
                largest = std::max(largest, metricValue(*stat, metric));

        // Alone, a value is not better than anything.
        for (std::size_t i = 0; i < runs.size(); ++i)
            drawRow(runs[i], stats[i], metric, largest, runs.size() > 1 && isBest(stats, i, metric));
        ImGui::Spacing();
    }
}

} // namespace sections

} // namespace Sortly
