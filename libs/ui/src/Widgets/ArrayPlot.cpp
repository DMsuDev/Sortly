// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/ArrayPlot.hpp"
#include "Sortly/Animation/BarMotion.hpp"
#include "Sortly/Animation/RunVisuals.hpp"
#include "Sortly/Animation/StateFade.hpp"
#include "Sortly/Layout/HeatmapGrid.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"

#include <imgui.h>
#include <implot.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <tuple>
#include <utility>
#include <vector>

namespace Sortly::ui {

namespace {

// A bar with more highlight color than this is drawn over its neighbors.
constexpr float kHighlightWeight = 0.01f;

// Lines view. Design pixels, except the opacity of the fill relative to its line.
constexpr float kLineWeight  = 2.0f;
constexpr float kPointRadius = 4.0f;
constexpr float kFillAlpha   = 0.30f;

// Heatmap. Design pixels, except the fractions of a cell's side.
constexpr float kPlotInset    = 6.0f; // Around the cells, like the padding of the other views.
constexpr float kCellGap      = 2.0f;
constexpr float kMaxGapShare  = 0.2f;
constexpr float kOutlineWidth = 3.0f;
constexpr float kOutlineShare = 0.18f;

struct BarBatch
{
    std::vector<float> x;
    std::vector<float> y;
    std::vector<ImU32> colors;

    void add(ImVec2 bar, ImU32 color)         { x.push_back(bar.x); y.push_back(bar.y); colors.push_back(color); }
    void clear() noexcept                     { x.clear(); y.clear(); colors.clear(); }
    [[nodiscard]] bool empty() const noexcept { return x.empty(); }
};

// Plain bars, then the highlighted ones, which stay on top while they move.
using BarBatches = std::array<BarBatch, 2>;
constexpr std::array<const char*, 2> kBatchLabels = { "Bars", "Highlights" };

// Reused across frames to avoid per-frame heap allocations on the UI thread.
BarBatches& acquireBatches()
{
    static thread_local BarBatches batches;
    for (BarBatch& batch : batches)
        batch.clear();
    return batches;
}

[[nodiscard]] ImVec2 barPosition(const BarMotion* motion, std::span<const SortValue> data, std::size_t slot)
{
    if (!motion)
        return { static_cast<float>(slot), static_cast<float>(data[slot]) };

    const std::size_t bar = motion->owner(slot);
    return { motion->x(bar), motion->height(bar) };
}

[[nodiscard]] ImVec4 stateColor(ElementState state, const ArrayPlotStyle& style)
{
    switch (state)
    {
        case ElementState::Idle:    return palette::withAlpha(palette::getColor(palette::Color::BarIdle), 0.90f);
        case ElementState::Placed:  return palette::withAlpha(style.accentColor, 0.88f);
        case ElementState::Pivot:   return palette::getColor(palette::Color::Violet);
        case ElementState::Compare: return palette::getColor(palette::Color::Warning);
        case ElementState::Write:   return palette::getColor(palette::Color::Danger);
        case ElementState::Sorted:  return palette::withAlpha(palette::getColor(palette::Color::Success), 0.88f);
        case ElementState::Count:   break;
    }
    return palette::getColor(palette::Color::Accent);
}

using StateColors = std::array<ImVec4, std::tuple_size_v<StateWeights>>;

[[nodiscard]] ImU32 mixColors(const StateColors& colors, const StateWeights& weights)
{
    ImVec4 mixed(0.0f, 0.0f, 0.0f, 0.0f);
    for (std::size_t i = 0uz; i < weights.size(); ++i)
    {
        mixed.x += colors[i].x * weights[i];
        mixed.y += colors[i].y * weights[i];
        mixed.z += colors[i].z * weights[i];
        mixed.w += colors[i].w * weights[i];
    }
    return ImGui::ColorConvertFloat4ToU32(mixed);
}

// How much of the color of an element comes from an operation running on it.
[[nodiscard]] float highlightWeight(const StateWeights& weights)
{
    return weights[std::to_underlying(ElementState::Pivot)] + weights[std::to_underlying(ElementState::Compare)] +
           weights[std::to_underlying(ElementState::Write)];
}

// The motion and fade that match the data, and the color of each state.
class Elements
{
public:
    Elements(std::span<const SortValue> data, const ArrayPlotState& state, const ArrayPlotStyle& style)
        : motion((state.motion && state.motion->size() == data.size()) ? state.motion : nullptr),
          m_Fade((motion && state.fade && state.fade->size() == data.size()) ? state.fade : nullptr)
    {
        for (std::size_t i = 0uz; i < m_Colors.size(); ++i)
            m_Colors[i] = stateColor(static_cast<ElementState>(i), style);
    }

    [[nodiscard]] const StateWeights& weights(std::size_t slot) const
    {
        static constexpr StateWeights s_idle{ 1.0f };
        return m_Fade ? m_Fade->weights(motion->owner(slot)) : s_idle;
    }

    [[nodiscard]] ImU32 color(const StateWeights& weights) const { return mixColors(m_Colors, weights); }

    const BarMotion* const motion;

private:
    const StateFade* m_Fade;
    StateColors      m_Colors{};
};

void renderBars(std::span<const SortValue> data, const ArrayPlotState& state, const ArrayPlotStyle& style)
{
    const Elements elements(data, state, style);

    BarBatches& batches = acquireBatches();
    for (std::size_t slot = 0uz; slot < data.size(); ++slot)
    {
        const StateWeights& weights = elements.weights(slot);
        batches[highlightWeight(weights) > kHighlightWeight ? 1 : 0].add(barPosition(elements.motion, data, slot),
                                                                         elements.color(weights));
    }

    for (std::size_t i = 0uz; i < batches.size(); ++i)
    {
        BarBatch& batch = batches[i];
        if (batch.empty())
            continue;

        ImPlotSpec spec{ ImPlotProp_LineColor, ImVec4(0.0f, 0.0f, 0.0f, 0.0f) };
        spec.FillColors = batch.colors.data();
        ImPlot::PlotBars(kBatchLabels[i], batch.x.data(), batch.y.data(),
                         static_cast<int>(batch.x.size()), style.barWidth, spec);
    }
}

// The color an element is outlined with in the heatmap, or transparent. Its fill already tells its
// value, so only the operations on it and the passing sorted sweep show.
// @p sorted is how much of the sorted color it has: that of its own fade, or of the sweep once finished.
[[nodiscard]] ImVec4 outlineColor(const StateWeights& weights, const ArrayPlotStyle& style, float sorted)
{
    ImVec4 mixed(0.0f, 0.0f, 0.0f, 0.0f);
    float  total = 0.0f;
    for (const ElementState state : { ElementState::Pivot, ElementState::Compare, ElementState::Write, ElementState::Sorted })
    {
        const float  amount = state == ElementState::Sorted ? sorted : weights[std::to_underlying(state)];
        const ImVec4 color  = stateColor(state, style);
        mixed.x += color.x * amount;
        mixed.y += color.y * amount;
        mixed.z += color.z * amount;
        total   += amount;
    }
    if (total <= kHighlightWeight)
        return { 0.0f, 0.0f, 0.0f, 0.0f };

    return { mixed.x / total, mixed.y / total, mixed.z / total, std::min(total, 1.0f) };
}

// A grid read like text. Cells never move: on a swap each one blends into its new value.
void renderHeatmap(std::span<const SortValue> data, const ArrayPlotState& state, const ArrayPlotStyle& style,
                   const ImVec2& size)
{
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 end(origin.x + size.x, origin.y + size.y);
    ImGui::Dummy(size);

    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(origin, end, palette::getColorU32(palette::Color::Clear, 0.80f));
    draw->AddRect(origin, end, palette::getColorU32(palette::Color::Border));
    if (data.empty())
        return;

    const Elements elements(data, state, style);
    const float    inset = scaled(kPlotInset);
    const ImVec2   area(size.x - inset * 2.0f, size.y - inset * 2.0f);
    const HeatmapGrid grid = solveHeatmapGrid(data.size(), area.x, area.y);
    const float cellW = area.x / static_cast<float>(grid.columns);
    const float cellH = area.y / static_cast<float>(grid.rows);
    const float side  = std::min(cellW, cellH);
    const float gap   = style.cellGap ? std::min(scaled(kCellGap), std::floor(side * kMaxGapShare)) : 0.0f;
    const float line  = std::clamp(std::floor(side * kOutlineShare), 1.0f, std::max(1.0f, scaled(kOutlineWidth)));
    const auto  top   = static_cast<float>(std::max<SortValue>(1, *std::ranges::max_element(data)));

    for (std::size_t slot = 0uz; slot < data.size(); ++slot)
    {
        const auto column = static_cast<float>(slot % grid.columns);
        const std::size_t fullRows = slot / grid.columns; // Whole rows above this cell.
        const auto row    = static_cast<float>(fullRows);
        // Whole pixels, so neighbors meet without seams.
        const ImVec2 min(std::floor(origin.x + inset + column * cellW), std::floor(origin.y + inset + row * cellH));
        const ImVec2 max(std::floor(origin.x + inset + (column + 1.0f) * cellW) - gap,
                         std::floor(origin.y + inset + (row + 1.0f) * cellH) - gap);

        const float value = elements.motion ? elements.motion->level(slot) : static_cast<float>(data[slot]);
        const ImU32 fill  = ImGui::ColorConvertFloat4ToU32(palette::heatColor(value / top));
        draw->AddRectFilled(min, max, fill);

        const StateWeights& weights = elements.weights(slot);
        const ImVec4 outline = outlineColor(weights, style,
                                            state.sweepSeconds > 0.0f
                                                ? RunVisual::sweepGlow(state.sweepSeconds, slot, data.size())
                                                : weights[std::to_underlying(ElementState::Sorted)]);
        if (outline.w <= 0.0f)
            continue;

        // The operation color, then a thin dark line that separates it from any cell color, then the cell.
        draw->AddRectFilled(min, max, ImGui::ColorConvertFloat4ToU32(outline));
        const auto inner = [&](float by, ImU32 color) {
            if (max.x - min.x > by * 2.0f && max.y - min.y > by * 2.0f)
                draw->AddRectFilled(ImVec2(min.x + by, min.y + by), ImVec2(max.x - by, max.y - by), color);
        };
        inner(line, palette::getColorU32(palette::Color::Clear, outline.w));
        inner(line + 1.0f, fill);
    }
}

// Elements stay in their slot and only their height changes: moving them sideways would knot the line.
void renderLines(std::span<const SortValue> data, const ArrayPlotState& state, const ArrayPlotStyle& style)
{
    const Elements elements(data, state, style);

    BarBatches& batches = acquireBatches();
    BarBatch&   line    = batches[0];
    BarBatch&   points  = batches[1];
    static thread_local std::vector<float> s_sizes;
    s_sizes.clear();

    for (std::size_t slot = 0uz; slot < data.size(); ++slot)
    {
        const StateWeights& weights = elements.weights(slot);
        const ImVec2 at(static_cast<float>(slot), elements.motion ? elements.motion->level(slot)
                                                                  : static_cast<float>(data[slot]));
        const ImU32 color = elements.color(weights);
        line.add(at, color);

        // A point grows on the highlighted elements and shrinks as their color fades.
        const float highlight = highlightWeight(weights);
        if (highlight > kHighlightWeight)
        {
            points.add(at, color);
            s_sizes.push_back(scaled(kPointRadius) * std::min(highlight, 1.0f));
        }
    }

    // Each segment takes the color of the element it starts at.
    ImPlotSpec spec;
    spec.LineColors = line.colors.data();
    spec.LineWeight = scaled(kLineWeight);
    if (style.filledLines)
    {
        spec.FillColors = line.colors.data();
        spec.FillAlpha  = kFillAlpha;
        spec.Flags      = ImPlotLineFlags_Shaded;
    }
    ImPlot::PlotLine("Line", line.x.data(), line.y.data(), static_cast<int>(line.x.size()), spec);

    if (points.empty())
        return;

    ImPlotSpec dots;
    dots.Marker           = ImPlotMarker_Circle;
    dots.MarkerSizes      = s_sizes.data();
    dots.MarkerFillColors = points.colors.data();
    dots.MarkerLineColors = points.colors.data();
    dots.Flags            = ImPlotScatterFlags_NoClip;
    ImPlot::PlotScatter("Points", points.x.data(), points.y.data(), static_cast<int>(points.x.size()), dots);
}

} // namespace

ImVec4 operationColor(SortOperationType type)
{
    switch (type)
    {
        case SortOperationType::Compare:   return palette::getColor(palette::Color::Warning);
        case SortOperationType::Swap:
        case SortOperationType::Overwrite: return palette::getColor(palette::Color::Danger);
        case SortOperationType::MarkSet:
        case SortOperationType::MarkClear: return palette::getColor(palette::Color::Violet);
        case SortOperationType::Sorted:    return palette::getColor(palette::Color::Success);
    }
    return palette::getColor(palette::Color::Accent);
}

void arrayPlot(const char* id, std::span<const SortValue> data, const ArrayPlotState& state,
               const ArrayPlotStyle& style, const ImVec2& size)
{
    if (style.view == ChartView::Heatmap) // Plain rectangles: no axes to set up.
    {
        renderHeatmap(data, state, style, size);
        return;
    }

    const ImVec4& border = palette::getColor(palette::Color::Border);

    ImPlot::PushStyleColor(ImPlotCol_FrameBg,    ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImPlot::PushStyleColor(ImPlotCol_PlotBg,     palette::withAlpha(palette::getColor(palette::Color::Clear), 0.80f));
    ImPlot::PushStyleColor(ImPlotCol_PlotBorder, border);
    ImPlot::PushStyleColor(ImPlotCol_AxisGrid,   palette::withAlpha(border, 0.25f));
    ImPlot::PushStyleVar(ImPlotStyleVar_PlotPadding, scaled(6.0f, 6.0f));

    if (ImPlot::BeginPlot(id, size, ImPlotFlags_CanvasOnly | ImPlotFlags_NoInputs))
    {
        constexpr ImPlotAxisFlags kNoAxisText =
            ImPlotAxisFlags_NoLabel | ImPlotAxisFlags_NoTickMarks | ImPlotAxisFlags_NoTickLabels;

        ImPlot::SetupAxes(nullptr, nullptr, ImPlotAxisFlags_NoDecorations, kNoAxisText | ImPlotAxisFlags_AutoFit);

        if (!data.empty())
        {
            const double top = static_cast<double>(std::max<SortValue>(1, *std::ranges::max_element(data))) * 1.1;
            ImPlot::SetupAxesLimits(-0.5, static_cast<double>(data.size()) - 0.5, 0.0, top, ImPlotCond_Always);
            ImPlot::SetupAxisTicks(ImAxis_Y1, 0.0, top, style.guideLines);
            switch (style.view)
            {
                case ChartView::Bars:  renderBars(data, state, style); break;
                case ChartView::Lines: renderLines(data, state, style); break;
                case ChartView::Heatmap: break;
            }
        }

        ImPlot::EndPlot();
    }

    ImPlot::PopStyleVar();
    ImPlot::PopStyleColor(4);
}

} // namespace Sortly::ui
