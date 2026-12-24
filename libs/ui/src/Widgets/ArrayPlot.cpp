// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Widgets/ArrayPlot.hpp"
#include "Sortly/Animation/BarMotion.hpp"
#include "Sortly/Animation/ElementState.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"

#include <imgui.h>
#include <implot.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include <vector>

namespace Sortly::ui {

namespace {

constexpr auto kStateCount = std::to_underlying(ElementState::Count);
// ImPlot item names, in ElementState order, which is also the draw order.
constexpr std::array<const char*, kStateCount> kStateLabels = { "Idle", "Placed", "Pivot", "Compare", "Write", "Sorted" };

struct BarBatch
{
    std::vector<float> x;
    std::vector<float> y;

    void add(ImVec2 bar) noexcept             { x.push_back(bar.x); y.push_back(bar.y); }
    void clear() noexcept                     { x.clear(); y.clear(); }
    [[nodiscard]] bool empty() const noexcept { return x.empty(); }
};

using BarBatches = std::array<BarBatch, kStateCount>;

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

void renderBars(std::span<const SortValue> data, const ArrayPlotState& state, const ArrayPlotStyle& style)
{
    const BarMotion* motion = (state.motion && state.motion->size() == data.size()) ? state.motion : nullptr;
    const float       sweep = std::clamp(state.sweep, 0.0f, 1.0f);
    const auto        swept = static_cast<std::size_t>(std::ceil(sweep * static_cast<float>(data.size())));

    BarBatches& batches = acquireBatches();
    for (std::size_t slot = 0uz; slot < data.size(); ++slot)
    {
        const ElementState element = state.playback ? elementState(*state.playback, motion, slot, swept)
                                                    : ElementState::Idle;
        batches[std::to_underlying(element)].add(barPosition(motion, data, slot));
    }

    for (std::size_t i = 0uz; i < kStateCount; ++i)
    {
        const BarBatch& batch = batches[i];
        if (batch.empty())
            continue;

        const ImPlotSpec spec{
            ImPlotProp_FillColor, stateColor(static_cast<ElementState>(i), style),
            ImPlotProp_LineColor, ImVec4(0.0f, 0.0f, 0.0f, 0.0f)
        };
        ImPlot::PlotBars(kStateLabels[i], batch.x.data(), batch.y.data(),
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
