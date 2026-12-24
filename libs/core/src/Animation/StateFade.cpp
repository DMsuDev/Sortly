// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Animation/StateFade.hpp"

#include <algorithm>
#include <cmath>

namespace Sortly {

namespace {

// Playback steps a highlight's trail lasts, within the fade-out limits.
constexpr float kTrailSteps = 16.0f;

[[nodiscard]] float fadeSeconds(ElementState target, float stepDelaySeconds)
{
    switch (target)
    {
        case ElementState::Pivot:
        case ElementState::Compare:
        case ElementState::Write:
            return std::min(StateFade::kFadeInSeconds, stepDelaySeconds * 0.5f);
        case ElementState::Sorted:
            return StateFade::kFadeOutSeconds;
        case ElementState::Idle:
        case ElementState::Placed:
        case ElementState::Count:
            break;
    }
    return std::clamp(stepDelaySeconds * kTrailSteps, StateFade::kMinFadeOutSeconds, StateFade::kFadeOutSeconds);
}

} // namespace

void StateFade::reset(std::size_t count)
{
    m_Weights.assign(count, StateWeights{ 1.0f }); // Idle is the first state.
}

void StateFade::update(std::size_t bar, ElementState target, float deltaTime, float stepDelaySeconds, bool smooth)
{
    const float duration = fadeSeconds(target, stepDelaySeconds);

    // exp(-3) leaves 5 %: the fade is all but done after `duration`.
    const float k = smooth && duration > 0.0f ? 1.0f - std::exp(-3.0f * deltaTime / duration) : 1.0f;

    StateWeights& weights = m_Weights[bar];
    for (std::size_t i = 0; i < weights.size(); ++i)
    {
        const float goal = i == static_cast<std::size_t>(std::to_underlying(target)) ? 1.0f : 0.0f;
        weights[i] += (goal - weights[i]) * k;
    }
}

} // namespace Sortly
