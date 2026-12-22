// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Animation/RunVisuals.hpp"

#include <algorithm>

namespace Sortly {

namespace {

// Easing time constant as a fraction of a step delay: bars cover 95 % of a move in 0.45 of it.
constexpr float kMotionSettle = 0.15f;

// Builds a vector indicating the step at which each element settles after the last operation affecting it.
std::vector<std::size_t> buildSettledAt(const SortRecording& recording)
{
    std::vector<std::size_t> settledAt(recording.initial.size(), 0);

    for (std::size_t i = 0; i < recording.operations.size(); ++i)
    {
        const auto& operation = recording.operations[i];
        const std::size_t settledStep = i + 1;

        if (operation.type == SortOperationType::Swap)
        {
            settledAt[static_cast<std::size_t>(operation.indexA)] = settledStep;
            settledAt[static_cast<std::size_t>(operation.indexB)] = settledStep;
        }
        else if (operation.type == SortOperationType::Overwrite)
        {
            settledAt[static_cast<std::size_t>(operation.indexA)] = settledStep;
        }
    }

    return settledAt;
}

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
        auto [entry, inserted] = m_Visuals.try_emplace(run.session->getSessionId());

        RunVisual& visual = entry->second;

        if (inserted)
        {
            const auto recording = run.session->getRecording();
            if (recording)
                visual.settledAt = buildSettledAt(*recording);
        }

        visual.motion.update(playback, deltaTime, easeSeconds, smooth);

        // Stepping back, Stop or a restart leave Finished, which rewinds the sweep.
        visual.sweepSeconds = playback.isFinished() ? visual.sweepSeconds + deltaTime : 0.0f;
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
