// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "SummaryPanel.hpp"

#include "Sortly/Scaling.hpp"
#include "Sortly/Icons.hpp"

#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include "Sortly/Model/RunComparison.hpp"
#include "Sortly/Kit/Overlay.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Kit/Scroll.hpp"
#include "Sortly/Kit/Text.hpp"
#include "Sortly/Widgets/RunCard.hpp"

#include <imgui.h>

#include <algorithm>
#include <ranges>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace Sortly {

namespace {

namespace palette = ui::palette;

std::string fullName(const Run& run) { return std::string(sortrace::toString(run.type)); }

// "Bubble Sort" -> "Bubble": column headers and chart labels are too narrow for the suffix.
std::string shortName(const Run& run)
{
    std::string name = fullName(run);
    constexpr const char suffix[] = " Sort";
    if (name.size() > sizeof(suffix) - 1 && name.compare(name.size() - (sizeof(suffix) - 1), sizeof(suffix) - 1, suffix) == 0)
        name.resize(name.size() - (sizeof(suffix) - 1));
    return name;
}

std::vector<RunStats> collectStats(std::span<const Run> runs)
{
    std::vector<RunStats> result;
    result.reserve(runs.size());

    for (const Run& run : runs)
    {
        if (run.ready())
            result.emplace_back(run.session->getStatistics());
        else
            result.emplace_back(std::nullopt);
    }
    return result;
}

void drawSummaryTable(std::span<const Run> runs, std::span<const RunStats> stats)
{
    const int columns = static_cast<int>(runs.size()) + 1;
    const bool highlightBest = runs.size() > 1;

    const ui::ScopedFont font(ui::fonts::Label);
    if (ImGui::BeginTable("##Summary", columns,
                          ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg))
    {
        ImGui::TableSetupColumn("Metric", ImGuiTableColumnFlags_WidthStretch, 1.5f);
        for (const Run& run : runs)
            ImGui::TableSetupColumn(shortName(run).c_str(), ImGuiTableColumnFlags_WidthStretch, 1.0f);

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextColored(palette::getColor(palette::Color::TextDim), "Metric");
        // 0uz is the C++23 unsigned std::size_t literal, so indexes keep the range's natural type.
        for (const auto& [i, run] : std::views::zip(std::views::iota(0uz), runs))
        {
            ImGui::TableNextColumn();
            ui::rightAlignedText(shortName(run), palette::getSlotColor(i));
        }

        for (const Metric metric : kMetrics)
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextColored(palette::getColor(palette::Color::Muted), "%s", metricLabel(metric));

            for (const auto& [i, stat] : std::views::zip(std::views::iota(0uz), stats))
            {
                ImGui::TableNextColumn();
                if (!stat.has_value())
                {
                    ui::rightAlignedText("-", palette::getColor(palette::Color::TextDim));
                    continue;
                }
                const bool best = highlightBest && isBest(stats, i, metric);
                const std::string text = ui::fittedMetric(*stat, metric, ImGui::GetContentRegionAvail().x);
                ui::rightAlignedText(text,
                                     best ? palette::getColor(palette::Color::Success) : palette::getColor(palette::Color::TextBright));
                const std::string full = ui::formatMetric(*stat, metric, false);
                if (text != full && ImGui::IsItemHovered())
                    ui::setTooltip("%s", full.c_str());
            }
        }

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextColored(palette::getColor(palette::Color::Muted), "Complexity");
        for (const Run& run : runs)
        {
            ImGui::TableNextColumn();
            ui::rightAlignedText(
                run.session ? run.session->getAlgorithmComplexity() : "-",
                palette::getColor(palette::Color::TextDim));
        }

        ImGui::EndTable();
    }
}

void drawMetricCombo(int& selected)
{
    ImGui::SetNextItemWidth(-1.0f);
    if (!ImGui::BeginCombo("##ChartMetric", metricLabel(kMetrics[static_cast<std::size_t>(selected)])))
        return;

    for (std::size_t i = 0; i < kMetrics.size(); ++i)
    {
        const bool isSelected = static_cast<int>(i) == selected;
        if (ImGui::Selectable(metricLabel(kMetrics[i]), isSelected))
            selected = static_cast<int>(i);
        if (isSelected)
            ImGui::SetItemDefaultFocus();
    }
    ImGui::EndCombo();
}

// One column per algorithm, scaled to the largest value; value on top, name below.
void drawBarChart(std::span<const Run> runs, Metric metric, float height)
{
    const ImVec2 pos   = ImGui::GetCursorScreenPos();
    const float  width = ImGui::GetContentRegionAvail().x;
    ImDrawList*  dl    = ImGui::GetWindowDrawList();

    dl->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + height), ui::toU32(palette::withAlpha(palette::getColor(palette::Color::Clear), 0.55f)),
                      ui::scaled(8.0f));

    const ui::ScopedFont font(ui::fonts::Label);
    const float labelH = ImGui::GetTextLineHeight();
    const float padX   = ui::scaled(10.0f);
    const float top    = pos.y + labelH + ui::scaled(8.0f);
    const float bottom = pos.y + height - labelH - ui::scaled(8.0f);
    const float areaH  = std::max(1.0f, bottom - top);

    for (int line = 0; line <= 3; ++line)
    {
        const float y = bottom - areaH * static_cast<float>(line) / 3.0f;
        dl->AddLine(ImVec2(pos.x + padX, y), ImVec2(pos.x + width - padX, y), palette::getColorU32(palette::Color::Border));
    }

    double maxValue = 0.0;
    for (const Run& run : runs)
        if (run.ready())
            maxValue = std::max(maxValue, metricValue(run.session->getStatistics(), metric));

    const float slotW = (width - padX * 2.0f) / static_cast<float>(runs.size());
    const float barW  = std::min(slotW * 0.62f, ui::scaled(46.0f));

    for (const auto& [i, run] : std::views::zip(std::views::iota(0uz), runs))
    {
        const float centerX = pos.x + padX + slotW * (static_cast<float>(i) + 0.5f);

        const std::string name = shortName(run);
        const float nameW = ImGui::CalcTextSize(name.c_str()).x;
        dl->AddText(ImVec2(centerX - nameW * 0.5f, bottom + ui::scaled(5.0f)), palette::getColorU32(palette::Color::Muted), name.c_str());

        if (!run.ready())
            continue;

        const SortStatistics& stats = run.session->getStatistics();
        const double value = metricValue(stats, metric);
        const float  barH  = maxValue > 0.0 ? std::max(ui::scaled(2.0f), areaH * static_cast<float>(value / maxValue)) : ui::scaled(2.0f);
        const ImVec2 barMin(centerX - barW * 0.5f, bottom - barH);

        dl->AddRectFilled(barMin, ImVec2(barMin.x + barW, bottom), ui::toU32(palette::getSlotColor(i)), ui::scaled(4.0f),
                          ImDrawFlags_RoundCornersTop);

        const std::string text = ui::fittedMetric(stats, metric, slotW - ui::scaled(4.0f));
        const float textW = ImGui::CalcTextSize(text.c_str()).x;
        dl->AddText(ImVec2(centerX - textW * 0.5f, barMin.y - labelH - ui::scaled(2.0f)), palette::getColorU32(palette::Color::TextBright),
                    text.c_str());
    }
    ImGui::Dummy(ImVec2(width, height));
}

void drawWinner(std::span<const Run> runs, std::span<const RunStats> stats)
{
    const bool comparable = stats.size() > 1;
    const bool done       = std::ranges::all_of(stats, [](const RunStats& s) { return s.has_value(); });

    const ui::ScopedColor bg(ImGuiCol_ChildBg, palette::getColor(palette::Color::SurfaceHi));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ui::scaled(14.0f, 12.0f));
    ImGui::BeginChild("Winner", ImVec2(0.0f, 0.0f),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::PopStyleVar();

    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x);
    if (!comparable)
    {
        ImGui::TextColored(palette::getColor(palette::Color::TextDim),
                           "Pick the Compare 2, 3 or 4 view to see which algorithm is the most efficient.");
    }
    else if (!done)
    {
        ImGui::TextColored(palette::getColor(palette::Color::TextDim),
                           "Waiting for every algorithm to finish building...");
    }
    else if (const auto winner = findWinner(stats))
    {
        {
            const ui::ScopedFont font(ui::fonts::Heading);
            ImGui::TextColored(palette::getColor(palette::Color::Warning), "%s", ICON_TROPHY);
            ImGui::SameLine(0.0f, ui::scaled(8.0f));
            if (winner->tie)
                ImGui::TextUnformatted("Tie for first place");
            else
                ImGui::TextColored(palette::getSlotColor(winner->index), "%s", fullName(runs[winner->index]).c_str());
        }

        if (!winner->tie)
            ImGui::TextColored(palette::getColor(palette::Color::Muted), "is the most efficient");

        {
            const ui::ScopedFont font(ui::fonts::Label);
            ImGui::TextColored(palette::getColor(palette::Color::TextDim),
                               "Best in %zu of %zu metrics", winner->wins.size(), kMetrics.size());
        }

        ImGui::Spacing();
        {
            const ui::ScopedFont font(ui::fonts::Label);
            for (const Metric metric : winner->wins)
            {
                ImGui::TextColored(palette::getColor(palette::Color::Success), "%s", ICON_CHECK);
                ImGui::SameLine(0.0f, ui::scaled(8.0f));
                ImGui::TextColored(palette::getColor(palette::Color::Muted), "%s", metricWinLabel(metric));
            }
        }
    }
    ImGui::PopTextWrapPos();

    ImGui::EndChild();
}

} // namespace

void SummaryPanel::draw(UiContext& ctx)
{
    const auto runs = ctx.run.runs();
    const auto stats = collectStats(runs);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ui::scaled(16.0f, 14.0f));
    ImGui::BeginChild("Summary", ImVec2(ctx.width, ctx.height),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();
    ui::beginScrollArea("##Scroll");

    ui::sectionLabel(ICON_LIST, "STATISTICS SUMMARY");
    ImGui::Spacing();
    if (runs.empty())
        ImGui::TextDisabled("No active run.");
    else
        drawSummaryTable(runs, stats);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ui::sectionLabel(ICON_CHART, "COMPARISON CHART");
    ImGui::Spacing();
    if (!runs.empty())
    {
        drawMetricCombo(m_ChartMetric);
        ImGui::Spacing();
        drawBarChart(runs, kMetrics[static_cast<std::size_t>(m_ChartMetric)], ui::scaled(140.0f));
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ui::sectionLabel(ICON_TROPHY, "WINNER");
    ImGui::Spacing();
    drawWinner(runs, stats);

    ImGui::EndChild(); // Scroll area
    ImGui::EndChild();
}

} // namespace Sortly
