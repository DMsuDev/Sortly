// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Animation/RunVisuals.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Sortly {

namespace {

// Easing time constant as a fraction of a step delay: bars cover 95 % of a move in 0.45 of it.
constexpr float kMotionSettle = 0.15f;

void copyValues(std::span<const SortValue> data, std::vector<float>& out)
{
    out.resize(data.size());
    std::ranges::transform(data, out.begin(), [](SortValue value) { return static_cast<float>(value); });
}

} // namespace

void RunVisuals::update(std::span<const Run> runs, float deltaTime, float stepDelayMs, bool smooth)
{
    // Time constant follows the step delay, so motion stays proportional at any speed.
    const float easeSeconds = stepDelayMs * 0.001f * kMotionSettle;

    m_Shown.resize(runs.size());
    for (std::size_t card = 0; card < runs.size(); ++card)
    {
        const Run& run = runs[card];
        if (!run.session)
            continue;

        const SortPlayback& playback = run.playback;
        const auto [entry, added] = m_Visuals.try_emplace(run.session->getSessionId());
        RunVisual& visual = entry->second;

        const std::span<const SortValue> data = run.currentData();
        std::vector<float>& shown = m_Shown[card];
        if (added)
        {
            std::vector<float> values;
            copyValues(data, values);
            visual.reveal.start(shown, std::move(values));
        }
        visual.reveal.update(deltaTime);
        if (!smooth || !playback.isStopped()) // Playing or stepping needs the real data on screen.
            visual.reveal.finish();

        if (visual.reveal.active())
            shown = visual.reveal.visible();
        else
            copyValues(data, shown);

        if (!run.ready())
            continue;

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
