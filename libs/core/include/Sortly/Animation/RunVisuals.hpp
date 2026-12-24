// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Animation/BarMotion.hpp"
#include "Sortly/Animation/StateFade.hpp"
#include "Sortly/Model/Run.hpp"

#include <algorithm>
#include <cstdint>
#include <span>
#include <unordered_map>

namespace Sortly {

/// @brief Animation state of one run.
struct RunVisual
{
    static constexpr float kSweepSeconds = 0.9f; // Total time to paint every bar green, left to right.

    BarMotion motion;
    StateFade fade;
    float sweepSeconds = 0.0f; // Time since the playback finished; 0 while it has not.

    /// @brief 0..1 fraction of the sweep already played.
    [[nodiscard]] float sweepProgress() const { return std::clamp(sweepSeconds / kSweepSeconds, 0.0f, 1.0f); }

    /// @brief True once the finished playback has also finished its sweep.
    [[nodiscard]] bool sweepDone() const { return sweepSeconds >= kSweepSeconds; }
};

/// @brief The animation state of every run, keyed by session. A new run gets new sessions, so no
/// stale bar identity can survive a restart.
class RunVisuals
{
public:
    /// @brief Advances the animation of every ready run and forgets the ones whose session is gone.
    /// @param stepDelayMs Time between playback steps; the bars' easing follows it.
    /// @param smooth      false = bars jump straight to their target.
    void update(std::span<const Run> runs, float deltaTime, float stepDelayMs, bool smooth);

    /// @return The visual state of @p run, or nullptr if it has none yet (not ready).
    [[nodiscard]] const RunVisual* visualFor(const Run& run) const;

private:
    std::unordered_map<std::uint32_t, RunVisual> m_Visuals;
};

} // namespace Sortly
