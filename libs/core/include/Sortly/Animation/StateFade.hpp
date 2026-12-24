// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Animation/ElementState.hpp"

#include <array>
#include <cstddef>
#include <utility>
#include <vector>

namespace Sortly {

/// @brief How much of each state's color an element shows. The weights add up to 1.
using StateWeights = std::array<float, std::to_underlying(ElementState::Count)>;

/// @brief Fades every element from the color of one state to the next. Weights are kept per bar, not
/// per slot, so they travel with their element through a swap.
class StateFade
{
public:
    static constexpr float kFadeInSeconds  = 0.08f; ///< Longest a highlight takes to appear.
    static constexpr float kFadeOutSeconds = 0.20f; ///< Everything else, and a highlight leaving.
    static constexpr float kMinFadeOutSeconds = 0.05f; ///< At top speed, so trails do not bury the highlights.

    /// @brief Every element goes back to Idle.
    void reset(std::size_t count);

    /// @param stepDelaySeconds Time between playback steps: a highlight appears within half of it.
    /// @param smooth           false = the color changes at once.
    void update(std::size_t bar, ElementState target, float deltaTime, float stepDelaySeconds, bool smooth);

    [[nodiscard]] std::size_t         size() const { return m_Weights.size(); }
    [[nodiscard]] const StateWeights& weights(std::size_t bar) const { return m_Weights[bar]; }

private:
    std::vector<StateWeights> m_Weights;
};

} // namespace Sortly
