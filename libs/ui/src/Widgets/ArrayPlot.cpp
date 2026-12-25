// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/ArrayPlot.hpp"
#include "Sortly/Animation/ChartElements.hpp"
#include "Sortly/Animation/RunVisuals.hpp"
#include "Sortly/Kit/Effects.hpp"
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

// Bars view. Design pixels, except fractions and opacities.
constexpr float       kBarShade   = 0.38f; // How far a bar turns to the plot's background at its base.
constexpr float       kHaloSpread = 6.0f;
constexpr float       kHaloAlpha  = 0.45f;
// The sorted sweep highlights many bars at once; past these, the rest go without a halo.
constexpr std::size_t kMaxHalos   = 16;

// Lines view. Design pixels, except the opacity of the fill relative to its line.
constexpr float kLineWeight  = 2.0f;
constexpr float kPointRadius = 4.0f;
constexpr float kFillAlpha   = 0.42f;
constexpr float kFillFloor   = 0.1f; // Of it, what is left at the axis.

// The pointer over the element an ArrayReveal is on. Design pixels.
constexpr float kMarkerWidth  = 10.0f;
constexpr float kMarkerHeight = 7.0f;
constexpr float kMarkerGap    = 3.0f; // Between its tip and the element.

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

// The colors of its states, turned toward the accent color as far as the cursor is on it.
[[nodiscard]] ImU32 elementColor(const StateColors& colors, const ChartElement& element)
{
    ImVec4 mixed(0.0f, 0.0f, 0.0f, 0.0f);
    for (std::size_t i = 0uz; i < element.weights.size(); ++i)
    {
        mixed.x += colors[i].x * element.weights[i];
        mixed.y += colors[i].y * element.weights[i];
        mixed.z += colors[i].z * element.weights[i];
        mixed.w += colors[i].w * element.weights[i];
    }
    const ImVec4& accent = palette::getColor(palette::Color::Accent);
    mixed.x = std::lerp(mixed.x, accent.x, element.glow);
    mixed.y = std::lerp(mixed.y, accent.y, element.glow);
    mixed.z = std::lerp(mixed.z, accent.z, element.glow);
    mixed.w = std::lerp(mixed.w, accent.w, element.glow);
    return ImGui::ColorConvertFloat4ToU32(mixed);
}

// How much of the color of an element comes from an operation running on it.
[[nodiscard]] float highlightWeight(const StateWeights& weights)
{
    return weights[std::to_underlying(ElementState::Pivot)] + weights[std::to_underlying(ElementState::Compare)] +
           weights[std::to_underlying(ElementState::Write)];
}

[[nodiscard]] StateColors stateColors(const ArrayPlotStyle& style)
{
    StateColors colors;
    for (std::size_t i = 0uz; i < colors.size(); ++i)
        colors[i] = stateColor(static_cast<ElementState>(i), style);
    return colors;
}

// A color @p amount / 256 of the way from @p from to @p to, two channels at a time.
[[nodiscard]] constexpr ImU32 mixColors(ImU32 from, ImU32 to, ImU32 amount)
{
    constexpr ImU32 kPair = 0x00FF00FF;
    const ImU32     keep  = 256 - amount;
    const ImU32     low   = (((from & kPair) * keep + (to & kPair) * amount) >> 8) & kPair;
    const ImU32     high  = (((from >> 8) & kPair) * keep + ((to >> 8) & kPair) * amount) & ~kPair;
    return low | high;
}

// Changes the color of the vertices added after @p first by how far down the plot each one is, from
// 0 at the top to 1 at the bottom. Adds no vertex, and every element keeps a color of its own.
// In integers: this runs on every vertex of every chart, and a trip through floats doubles the frame.
template <typename Shade>
void shadeByHeight(ImDrawList& list, int first, Shade shade)
{
    const float top    = ImPlot::GetPlotPos().y;
    const float height = std::max(ImPlot::GetPlotSize().y, 1.0f);
    for (int i = first; i < list.VtxBuffer.Size; ++i)
    {
        ImDrawVert& vertex = list.VtxBuffer[i];
        vertex.col         = shade(vertex.col, std::clamp((vertex.pos.y - top) / height, 0.0f, 1.0f));
    }
}

// A halo of its own color around each highlighted bar. Inside a plot.
void renderHalos(const BarBatch& batch, double barWidth)
{
    // On a light background it reads as a smudge.
    const ImVec4& ground = palette::getColor(palette::Color::Clear);
    if (ground.x + ground.y + ground.z > 1.5f)
        return;

    ImPlot::PushPlotClipRect();
    for (std::size_t i = 0uz; i < std::min(batch.x.size(), kMaxHalos); ++i)
    {
        const ImVec2 min = ImPlot::PlotToPixels(static_cast<double>(batch.x[i]) - barWidth * 0.5,
                                                static_cast<double>(batch.y[i]));
        const ImVec2 max = ImPlot::PlotToPixels(static_cast<double>(batch.x[i]) + barWidth * 0.5, 0.0);
        glow(*ImPlot::GetPlotDrawList(), min, max, 0.0f, scaled(kHaloSpread),
             ImGui::ColorConvertU32ToFloat4(batch.colors[i]), kHaloAlpha);
    }
    ImPlot::PopPlotClipRect();
}

void renderBars(std::span<const ChartElement> elements, const ArrayPlotStyle& style)
{
    const StateColors colors  = stateColors(style);
    BarBatches&       batches = acquireBatches();
    for (const ChartElement& element : elements)
    {
        const float highlight = std::max(highlightWeight(element.weights), element.glow);
        batches[highlight > kHighlightWeight ? 1 : 0].add(ImVec2(element.x, element.value), elementColor(colors, element));
    }

    for (std::size_t i = 0uz; i < batches.size(); ++i)
    {
        BarBatch& batch = batches[i];
        if (batch.empty())
            continue;

        if (i == 1) // The highlighted ones.
            renderHalos(batch, style.barWidth);

        ImPlotSpec spec{ ImPlotProp_LineColor, ImVec4(0.0f, 0.0f, 0.0f, 0.0f) };
        spec.FillColors = batch.colors.data();
        ImDrawList& list  = *ImPlot::GetPlotDrawList();
        const int   first = list.VtxBuffer.Size;
        ImPlot::PlotBars(kBatchLabels[i], batch.x.data(), batch.y.data(),
                         static_cast<int>(batch.x.size()), style.barWidth, spec);

        const ImU32 ground = palette::getColorU32(palette::Color::Clear);
        shadeByHeight(list, first, [ground](ImU32 color, float depth) {
            const ImU32 to = (ground & ~IM_COL32_A_MASK) | (color & IM_COL32_A_MASK); // Its own opacity.
            return mixColors(color, to, static_cast<ImU32>(kBarShade * depth * 256.0f));
        });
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

// How much of the array the elements of a chart stand for.
struct ChartSpan
{
    std::size_t count = 0; // Size of the whole array, which the elements may be a sample of.
    std::size_t slots = 0; // Elements drawn once every one has entered.
    float       shown = 0; // Elements the view spans now, with decimals while one is coming in.
};

// A grid read like text. Cells never move: on a swap each one blends into its new value.
// @p top is the value the hottest color stands for.
void renderHeatmap(std::span<const ChartElement> elements, const ChartSpan& span, float top, float sweepSeconds,
                   const ArrayPlotStyle& style, const ImVec2& size)
{
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 end(origin.x + size.x, origin.y + size.y);
    ImGui::Dummy(size);

    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(origin, end, palette::getColorU32(palette::Color::Clear, 0.80f));
    draw->AddRect(origin, end, palette::getColorU32(palette::Color::Border));
    if (elements.empty())
        return;

    const float    inset = scaled(kPlotInset);
    const ImVec2   area(size.x - inset * 2.0f, size.y - inset * 2.0f);
    // Sized for the final array, so cells stay where they are while elements enter; with more of them
    // than that, the rows get thinner as they leave.
    const HeatmapGrid grid = solveHeatmapGrid(span.slots, area.x, area.y);
    const float rows  = std::max(static_cast<float>(grid.rows), span.shown / static_cast<float>(grid.columns));
    const float cellW = area.x / static_cast<float>(grid.columns);
    const float cellH = area.y / rows;
    const float side  = std::min(cellW, cellH);
    const float gap   = style.cellGap ? std::min(scaled(kCellGap), std::floor(side * kMaxGapShare)) : 0.0f;
    const float line  = std::clamp(std::floor(side * kOutlineShare), 1.0f, std::max(1.0f, scaled(kOutlineWidth)));

    draw->PushClipRect(ImVec2(origin.x + inset, origin.y + inset), ImVec2(end.x - inset, end.y - inset), true);
    for (std::size_t i = 0uz; i < elements.size(); ++i)
    {
        const ChartElement& element = elements[i];
        const auto column = static_cast<float>(i % grid.columns);
        const std::size_t fullRows = i / grid.columns; // Whole rows above this cell.
        const auto row    = static_cast<float>(fullRows);
        // Whole pixels, so neighbors meet without seams.
        const ImVec2 min(std::floor(origin.x + inset + column * cellW), std::floor(origin.y + inset + row * cellH));
        const ImVec2 max(std::floor(origin.x + inset + (column + 1.0f) * cellW) - gap,
                         std::floor(origin.y + inset + (row + 1.0f) * cellH) - gap);

        const ImU32 fill = ImGui::ColorConvertFloat4ToU32(palette::heatColor(element.value / top));
        draw->AddRectFilled(min, max, fill);

        ImVec4 outline = outlineColor(element.weights, style,
                                      sweepSeconds > 0.0f
                                          ? RunVisual::sweepGlow(sweepSeconds, element.slot, span.count)
                                          : element.weights[std::to_underlying(ElementState::Sorted)]);
        if (element.glow > outline.w)
            outline = palette::withAlpha(palette::getColor(palette::Color::Accent), element.glow);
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
    draw->PopClipRect();
}

// Elements stay in their slot and only their height changes: moving them sideways would knot the line.
void renderLines(std::span<const ChartElement> elements, const ArrayPlotStyle& style)
{
    const StateColors colors  = stateColors(style);
    BarBatches&       batches = acquireBatches();
    BarBatch&         line    = batches[0];
    BarBatch&         points  = batches[1];
    static thread_local std::vector<float> s_sizes;
    s_sizes.clear();

    for (const ChartElement& element : elements)
    {
        const ImVec2 at(element.x, element.value);
        const ImU32  color = elementColor(colors, element);
        line.add(at, color);

        // A point grows on the highlighted elements and shrinks as their color fades.
        const float highlight = std::max(highlightWeight(element.weights), element.glow);
        if (highlight > kHighlightWeight)
        {
            points.add(at, color);
            s_sizes.push_back(scaled(kPointRadius) * std::min(highlight, 1.0f));
        }
    }

    // Each segment takes the color of the element it starts at.
    if (style.filledLines)
    {
        // On its own, so only the fill fades; the line over it stays whole. An item of its own too:
        // ImPlot remembers a color per item, and this one has no line. FillColor only has to be opaque.
        ImPlotSpec fill{ ImPlotProp_LineColor, ImVec4(0.0f, 0.0f, 0.0f, 0.0f) };
        fill.FillColor  = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
        fill.FillColors = line.colors.data();
        fill.FillAlpha  = kFillAlpha;
        fill.Flags      = ImPlotLineFlags_Shaded;
        ImDrawList& list  = *ImPlot::GetPlotDrawList();
        const int   first = list.VtxBuffer.Size;
        ImPlot::PlotLine("Fill", line.x.data(), line.y.data(), static_cast<int>(line.x.size()), fill);
        shadeByHeight(list, first, [](ImU32 color, float depth) {
            const auto  left  = static_cast<ImU32>(std::lerp(1.0f, kFillFloor, depth) * 256.0f);
            const ImU32 alpha = (((color >> IM_COL32_A_SHIFT) & 0xFF) * left) >> 8;
            return (color & ~IM_COL32_A_MASK) | (alpha << IM_COL32_A_SHIFT);
        });
    }

    ImPlotSpec spec;
    spec.LineColors = line.colors.data();
    spec.LineWeight = scaled(kLineWeight);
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

// A pointer over the element the pass is on. Inside a plot.
void renderCursorMarker(double x, double value)
{
    const ImVec2 origin = ImPlot::GetPlotPos();
    const float  half   = scaled(kMarkerWidth) * 0.5f;
    const float  right  = std::max(origin.x + half, origin.x + ImPlot::GetPlotSize().x - half);
    const ImVec2 point  = ImPlot::PlotToPixels(x, value);
    // An element entering at the edge is only partly in view; its pointer stays whole.
    const float  at     = std::clamp(point.x, origin.x + half, right);
    const float  tip    = point.y - scaled(kMarkerGap);
    const float  base   = tip - scaled(kMarkerHeight);

    ImPlot::PushPlotClipRect();
    ImPlot::GetPlotDrawList()->AddTriangleFilled(ImVec2(at - half, base), ImVec2(at + half, base), ImVec2(at, tip),
                                                 palette::getColorU32(palette::Color::Accent));
    ImPlot::PopPlotClipRect();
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
    // Reused across frames, like the batches.
    static thread_local std::vector<ChartElement> s_elements;
    const ArrayReveal* reveal = state.reveal && state.reveal->active() ? state.reveal : nullptr;

    // Sampled for the size it will have, so the factor does not change halfway.
    const std::size_t count  = reveal ? reveal->size() : data.size();
    const auto        stride = static_cast<std::size_t>(effectiveDownsample(style.downsample, count));
    if (reveal)
        collectElements(*reveal, static_cast<int>(stride), s_elements);
    else
        collectElements(data, state.motion, state.fade, static_cast<int>(stride), style.view == ChartView::Bars, s_elements);

    ChartSpan span{ .count = count, .slots = s_elements.size(), .shown = static_cast<float>(s_elements.size()) };
    if (reveal)
    {
        span.slots = (count + stride - 1) / stride;
        span.shown = std::max(1.0f, reveal->shown() / static_cast<float>(stride));
    }

    float highest = 1.0f;
    if (reveal)
        highest = std::max(highest, reveal->top());
    else if (!data.empty())
        highest = std::max(highest, static_cast<float>(*std::ranges::max_element(data)));

    if (style.view == ChartView::Heatmap) // Plain rectangles: no axes to set up.
    {
        renderHeatmap(s_elements, span, highest, state.sweepSeconds, style, size);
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
            const double top = static_cast<double>(highest) * 1.1; // Of every value, so sampling keeps the scale.
            // Bars take half a slot on each side of their element; a line ends on the first and the last.
            const bool   lines = style.view == ChartView::Lines;
            const double last  = static_cast<double>(span.shown) - 1.0;
            ImPlot::SetupAxesLimits(lines ? 0.0 : -0.5, lines ? std::max(last, 1.0) : last + 0.5, 0.0, top,
                                    ImPlotCond_Always);
            ImPlot::SetupAxisTicks(ImAxis_Y1, 0.0, top, style.guideLines);
            switch (style.view)
            {
                case ChartView::Bars:  renderBars(s_elements, style); break;
                case ChartView::Lines: renderLines(s_elements, style); break;
                case ChartView::Heatmap: break;
            }
            if (const auto cursor = reveal ? reveal->cursor() : std::nullopt)
            {
                const std::size_t drawn = std::min(*cursor / stride, s_elements.size() - 1); // Its group's element.
                renderCursorMarker(static_cast<double>(drawn), static_cast<double>(s_elements[drawn].value));
            }
        }

        ImPlot::EndPlot();
    }

    ImPlot::PopStyleVar();
    ImPlot::PopStyleColor(4);
}

} // namespace Sortly::ui
