// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Animation/RunVisuals.hpp"

#include <algorithm>
#include <cmath>

namespace Sortly {

namespace {

// Easing time constant as a fraction of a step delay: bars cover 95 % of a move in 0.45 of it.
constexpr float kMotionSettle = 0.15f;

} // namespace

void RunVisuals::update(std::span<const Run> runs, float deltaTime, float stepDelayMs, bool smooth)
{
    // Time constant follows the step delay, so motion stays proportional at any speed.
    const float easeSeconds = stepDelayMs * 0.001f * kMotionSettle;

    for (const Run& run : runs)
    {
        if (!run.ready())
            continue;

        const SortPlayback& playback = run.playback;
        RunVisual& visual = m_Visuals[run.session->getSessionId()];

        const bool jumped = visual.motion.update(playback, deltaTime, easeSeconds, smooth);

        // Stepping back, Stop or a restart leave Finished, which rewinds the sweep.
        visual.sweepSeconds = playback.isFinished() ? visual.sweepSeconds + deltaTime : 0.0f;

        const std::size_t count = visual.motion.size();
        if (jumped || visual.fade.size() != count)
            visual.fade.reset(count);

        const auto swept = static_cast<std::size_t>(std::ceil(visual.sweepProgress() * static_cast<float>(count)));
        for (std::size_t slot = 0; slot < count; ++slot)
            visual.fade.update(visual.motion.owner(slot), elementState(playback, &visual.motion, slot, swept),
                               deltaTime, stepDelayMs * 0.001f, smooth);
    }

    std::erase_if(m_Visuals, [runs](const auto& entry) {
        return std::ranges::none_of(runs, [&entry](const Run& run) {
            return run.session && run.session->getSessionId() == entry.first;
        });
    });
}

const RunVisual* RunVisuals::visualFor(const Run& run) const
{
    if (!run.session)
        return nullptr;

    const auto found = m_Visuals.find(run.session->getSessionId());
    return found != m_Visuals.end() ? &found->second : nullptr;
}

} // namespace Sortly
