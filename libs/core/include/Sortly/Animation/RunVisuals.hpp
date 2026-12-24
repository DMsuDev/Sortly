// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Animation/ArrayReveal.hpp"
#include "Sortly/Animation/BarMotion.hpp"
#include "Sortly/Animation/StateFade.hpp"
#include "Sortly/Model/Run.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <unordered_map>
#include <vector>

namespace Sortly {

/// @brief Animation state of one run.
struct RunVisual
{
    static constexpr float kSweepSeconds = 0.9f; // Total time to paint every bar green, left to right.
    static constexpr float kGlowSeconds  = 0.4f; // How long the sorted flash of one element lasts.

    ArrayReveal reveal; // The pass from what the card showed before to the data of this run.
    BarMotion motion;
    StateFade fade;
    float sweepSeconds = 0.0f; // Time since the playback finished; 0 while it has not.

    /// @brief 0..1 fraction of the sweep already played.
    [[nodiscard]] float sweepProgress() const { return std::clamp(sweepSeconds / kSweepSeconds, 0.0f, 1.0f); }

    /// @brief The sorted flash of @p slot, @p seconds into the sweep, for views that do not stay green:
    /// 0 until the sweep reaches it, 1 as it does and back to 0 shortly after.
    [[nodiscard]] static float sweepGlow(float seconds, std::size_t slot, std::size_t count)
    {
        if (count == 0)
            return 0.0f;

        const float age = seconds - kSweepSeconds * static_cast<float>(slot) / static_cast<float>(count);
        return age < 0.0f ? 0.0f : std::clamp(1.0f - age / kGlowSeconds, 0.0f, 1.0f);
    }

    /// @brief True once the finished playback has also finished its sweep.
    [[nodiscard]] bool sweepDone() const { return sweepSeconds >= kSweepSeconds; }
};

/// @brief The animation state of every run, keyed by session. A new run gets new sessions, so no
/// stale bar identity can survive a restart. Only what each card last showed carries over.
class RunVisuals
{
public:
    /// @brief Advances the animation of every run and forgets the ones whose session is gone.
    /// @param stepDelayMs Time between playback steps; the bars' easing follows it.
    /// @param smooth      false = everything jumps straight to its target.
    void update(std::span<const Run> runs, float deltaTime, float stepDelayMs, bool smooth);

    /// @return The visual state of @p run, or nullptr if it has none (no session).
    [[nodiscard]] const RunVisual* visualFor(const Run& run) const;

private:
    std::unordered_map<std::uint32_t, RunVisual> m_Visuals;
    std::vector<std::vector<float>>              m_Shown; // Per card, what it showed on the last frame.
};

} // namespace Sortly
