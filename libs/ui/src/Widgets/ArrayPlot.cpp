// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/ArrayPlot.hpp"
#include "Sortly/Animation/BarMotion.hpp"
#include "Sortly/Animation/StateFade.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"

#include <imgui.h>
#include <implot.h>

#include <algorithm>
#include <array>
#include <tuple>
#include <utility>
#include <vector>

namespace Sortly::ui {

namespace {

// A bar with more highlight color than this is drawn over its neighbors.
constexpr float kHighlightWeight = 0.01f;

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

[[nodiscard]] bool isHighlighted(const StateWeights& weights)
{
    return weights[std::to_underlying(ElementState::Pivot)] + weights[std::to_underlying(ElementState::Compare)] +
           weights[std::to_underlying(ElementState::Write)] > kHighlightWeight;
}

void renderBars(std::span<const SortValue> data, const ArrayPlotState& state, const ArrayPlotStyle& style)
{
    const BarMotion* motion = (state.motion && state.motion->size() == data.size()) ? state.motion : nullptr;
    const StateFade* fade   = (motion && state.fade && state.fade->size() == data.size()) ? state.fade : nullptr;

    StateColors colors;
    for (std::size_t i = 0uz; i < colors.size(); ++i)
        colors[i] = stateColor(static_cast<ElementState>(i), style);
    const StateWeights idle{ 1.0f };

    BarBatches& batches = acquireBatches();
    for (std::size_t slot = 0uz; slot < data.size(); ++slot)
    {
        const StateWeights& weights = fade ? fade->weights(motion->owner(slot)) : idle;
        batches[isHighlighted(weights) ? 1 : 0].add(barPosition(motion, data, slot), mixColors(colors, weights));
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
            renderBars(data, state, style);
        }

        ImPlot::EndPlot();
    }

    ImPlot::PopStyleVar();
    ImPlot::PopStyleColor(4);
}

} // namespace Sortly::ui
