// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Gui/Widgets/ArrayPlot.hpp"
#include "Sortly/Gui/Animation/BarMotion.hpp"
#include "Sortly/Gui/Scaling.hpp"
#include "Sortly/Gui/Theme/Palette.hpp"

#include <imgui.h>
#include <implot.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include <vector>

namespace Sortly::ui {

namespace {

// Draw order from background to foreground.
enum class BarState : std::size_t { Idle, Placed, Pivot, Active, Sorted, Count };

constexpr auto kStateCount = std::to_underlying(BarState::Count);
constexpr std::array<const char*, kStateCount> kStateLabels = { "Idle", "Placed", "Pivot", "Active", "Sorted" };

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

struct PlotContext
{
    const SortOperation* operation  = nullptr;
    int                  pivotIndex = -1;
    bool                 sorted     = false;
    std::size_t          sweptCount = 0;
    std::size_t          stepIndex  = 0;
    bool                 hasSteps   = false;
};

[[nodiscard]] PlotContext resolveContext(const ArrayPlotState& state, std::size_t count)
{
    PlotContext ctx;
    const SortPlayback* pb = state.playback;
    if (!pb)
        return ctx;

    ctx.sorted = pb->isFinished();
    if (ctx.sorted)
    {
        const float fraction = std::clamp(state.sweep, 0.0f, 1.0f);
        ctx.sweptCount = static_cast<std::size_t>(std::ceil(fraction * static_cast<float>(count)));
        return ctx;
    }

    if (pb->isStopped())
        return ctx;

    ctx.operation  = pb->getCurrentOperation();
    ctx.pivotIndex = pb->getMarkIndex(sortrace::MarkRole::Pivot);
    ctx.stepIndex  = pb->getCurrentOperationIndex();
    ctx.hasSteps   = true;
    return ctx;
}

[[nodiscard]] bool touchesSlot(const SortOperation* op, std::size_t slot) noexcept
{
    const int index = static_cast<int>(slot);
    return op && (op->indexA == index || op->indexB == index);
}

[[nodiscard]] bool isPlaced(const BarMotion* motion, std::span<const SortValue> data, std::size_t slot,
                            const PlotContext& ctx, std::span<const std::size_t> settledAt)
{
    if (!ctx.hasSteps || slot >= settledAt.size() || ctx.stepIndex < settledAt[slot])
        return false;
    if (!motion)
        return true;

    const std::size_t bar = motion->owner(slot);
    return std::abs(motion->x(bar) - static_cast<float>(slot)) < 0.05f &&
           std::abs(motion->height(bar) - static_cast<float>(data[slot])) < 0.5f;
}

[[nodiscard]] BarState classify(std::size_t slot, std::span<const SortValue> data,
                                const PlotContext& ctx, const BarMotion* motion,
                                std::span<const std::size_t> settledAt)
{
    if (ctx.sorted)
        return slot < ctx.sweptCount ? BarState::Sorted : BarState::Placed;

    if (std::cmp_equal(ctx.pivotIndex, slot))
        return BarState::Pivot;

    if (touchesSlot(ctx.operation, slot))
        return BarState::Active;

    if (isPlaced(motion, data, slot, ctx, settledAt))
        return BarState::Placed;

    return BarState::Idle;
}

[[nodiscard]] ImVec2 barPosition(const BarMotion* motion, std::span<const SortValue> data, std::size_t slot)
{
    if (!motion)
        return { static_cast<float>(slot), static_cast<float>(data[slot]) };

    const std::size_t bar = motion->owner(slot);
    return { motion->x(bar), motion->height(bar) };
}

[[nodiscard]] ImVec4 stateColor(BarState state, const SortOperation* op, const ArrayPlotStyle& style)
{
    switch (state)
    {
        case BarState::Idle:   return palette::withAlpha(palette::getColor(palette::Color::BarIdle), 0.90f);
        case BarState::Placed: return palette::withAlpha(style.accentColor, 0.88f);
        case BarState::Pivot:  return palette::getColor(palette::Color::Violet);
        case BarState::Active: return op ? operationColor(op->type) : palette::getColor(palette::Color::Accent);
        case BarState::Sorted: return palette::withAlpha(palette::getColor(palette::Color::Success), 0.88f);
        case BarState::Count:  break;
    }
    return palette::getColor(palette::Color::Accent);
}

void renderBars(std::span<const SortValue> data, const ArrayPlotState& state, const ArrayPlotStyle& style)
{
    const BarMotion* motion = (state.motion && state.motion->size() == data.size()) ? state.motion : nullptr;
    const PlotContext ctx   = resolveContext(state, data.size());

    BarBatches& batches = acquireBatches();
    for (std::size_t slot = 0uz; slot < data.size(); ++slot)
    {
        const BarState barState = classify(slot, data, ctx, motion, state.settledAt);
        batches[std::to_underlying(barState)].add(barPosition(motion, data, slot));
    }

    for (std::size_t i = 0uz; i < kStateCount; ++i)
    {
        const BarBatch& batch = batches[i];
        if (batch.empty())
            continue;

        const ImPlotSpec spec{
            ImPlotProp_FillColor, stateColor(static_cast<BarState>(i), ctx.operation, style),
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
