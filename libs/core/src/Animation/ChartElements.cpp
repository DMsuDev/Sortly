// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Animation/ChartElements.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Sortly {

namespace {

constexpr std::array kHighlights = { ElementState::Pivot, ElementState::Compare, ElementState::Write };

// The member the algorithm used last, so that the drawn element moves with whatever happens in its
// group. The first one until then.
[[nodiscard]] std::size_t latestTouched(const BarMotion& motion, std::size_t first, std::size_t last)
{
    std::size_t latest = first;
    for (std::size_t slot = first + 1; slot < last; ++slot)
    {
        if (motion.touched(slot) > motion.touched(latest))
            latest = slot;
    }
    return latest;
}

// The strongest of each highlight among the slots of the group; the rest of the color is that of the
// drawn element.
[[nodiscard]] StateWeights groupWeights(const BarMotion& motion, const StateFade& fade, std::size_t first,
                                        std::size_t last, std::size_t drawn)
{
    const StateWeights& own = fade.weights(motion.owner(drawn));

    StateWeights group{};
    float highlighted = 0.0f;
    float ownHighlight = 0.0f;
    for (const ElementState state : kHighlights)
    {
        const auto i = static_cast<std::size_t>(std::to_underlying(state));
        for (std::size_t slot = first; slot < last; ++slot)
            group[i] = std::max(group[i], fade.weights(motion.owner(slot))[i]);
        highlighted += group[i];
        ownHighlight += own[i];
    }

    // Two members can be in different operations: together they cannot take more than the whole color.
    const float scale = highlighted > 1.0f ? 1.0f / highlighted : 1.0f;
    const float rest  = std::max(0.0f, 1.0f - highlighted);
    for (std::size_t i = 0; i < group.size(); ++i)
    {
        const bool isHighlight = std::ranges::find(kHighlights, static_cast<ElementState>(i)) != kHighlights.end();
        if (isHighlight)
            group[i] *= scale;
        else if (ownHighlight < 1.0f)
            group[i] = own[i] * rest / (1.0f - ownHighlight);
    }
    return group;
}

} // namespace

int effectiveDownsample(int chosen, std::size_t count)
{
    int best = 1;
    for (const int factor : kDownsampleFactors)
    {
        const auto step = static_cast<std::size_t>(factor);
        if (factor <= chosen && (count + step - 1) / step >= static_cast<std::size_t>(kMinDrawnElements))
            best = factor;
    }
    return best;
}

void collectElements(std::span<const SortValue> data, const BarMotion* motion, const StateFade* fade,
                     int step, bool slide, std::vector<ChartElement>& out)
{
    if (motion && motion->size() != data.size())
        motion = nullptr;
    if (!motion || (fade && fade->size() != data.size()))
        fade = nullptr;

    const auto stride = static_cast<std::size_t>(std::max(step, 1));
    slide = slide && stride == 1;

    out.clear();
    for (std::size_t first = 0; first < data.size(); first += stride)
    {
        const std::size_t last = std::min(first + stride, data.size());
        const std::size_t slot = motion && stride > 1 ? latestTouched(*motion, first, last) : first;

        ChartElement element{ .slot  = slot,
                              .x     = static_cast<float>(out.size()),
                              .value = static_cast<float>(data[slot]),
                              .weights = { 1.0f }, }; // Idle is the first state.
        if (motion && slide)
        {
            const std::size_t bar = motion->owner(slot);
            element.x     = motion->x(bar);
            element.value = motion->height(bar);
        }
        else if (motion)
        {
            element.value = motion->level(slot);
        }

        if (fade)
            element.weights = stride == 1 ? fade->weights(motion->owner(slot))
                                          : groupWeights(*motion, *fade, first, last, slot);
        out.push_back(element);
    }
}

void collectElements(const ArrayReveal& reveal, int step, std::vector<ChartElement>& out)
{
    const auto stride = static_cast<std::size_t>(std::max(step, 1));
    const auto shown  = static_cast<std::size_t>(std::ceil(reveal.shown()));

    out.clear();
    for (std::size_t first = 0; first < shown; first += stride)
    {
        ChartElement element{ .slot  = first,
                              .x     = static_cast<float>(out.size()),
                              .value = reveal.value(first),
                              .weights = { 1.0f }, };
        for (std::size_t slot = first; slot < std::min(first + stride, shown); ++slot)
            element.glow = std::max(element.glow, reveal.glow(slot));
        out.push_back(element);
    }
}

} // namespace Sortly
