// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/RunController.hpp"

#include <vigil/logging/log_system.h>

#include <algorithm>
#include <chrono>
#include <utility>

namespace Sortly {

namespace {

constexpr std::chrono::microseconds kComputeBudget{2500};

RunError toRunError(SessionError error)
{
    switch (error)
    {
        case SessionError::NoAlgorithm: return RunError::NoAlgorithm;
        case SessionError::NoData:      return RunError::NoData;
        case SessionError::None:        break;
    }
    return RunError::Unknown;
}

RunError toRunError(sortrace::ComputeError error)
{
    switch (error)
    {
        case sortrace::ComputeError::NoAlgorithm:         return RunError::NoAlgorithm;
        case sortrace::ComputeError::NoData:              return RunError::NoData;
        case sortrace::ComputeError::TooLargeForBlocking: return RunError::TooLarge;
        case sortrace::ComputeError::AlgorithmThrew:      return RunError::AlgorithmFailed;
    }
    return RunError::Unknown;
}

} // namespace

void RunController::start(const RunSettings& settings)
{
    m_Runs.clear();
    m_Applied = settings;
    m_Runs.reserve(settings.algorithms.size());

    for (const auto [type, color] : settings.algorithms)
    {
        Run run;
        run.type  = type;
        run.color = color;

        SessionResult result = m_Factory ? m_Factory(type, settings) : SessionResult{ .session = nullptr, .error = SessionError::NoAlgorithm };
        if (result.session)
        {
            run.session = std::move(result.session);
            run.playback.setLogSink(vigilLogSink());
            run.playback.setDelayMs(m_DelayMs);
            run.computing = true;
        }
        else
        {
            run.error = toRunError(result.error);
            VIGIL_LOG_ERROR("Could not create a sorting session: {}", toString(run.error));
        }
        m_Runs.push_back(std::move(run));
    }
}

void RunController::updateComputation()
{
    std::size_t pending = 0;
    for (const Run& run : m_Runs)
        pending += run.computing ? 1 : 0;
    if (pending == 0)
        return;

    // Every run gets an equal share so none of them starves the others (or the frame).
    const auto share = kComputeBudget / static_cast<std::chrono::microseconds::rep>(pending);

    for (Run& run : m_Runs)
    {
        if (!run.computing)
            continue;

        const auto result = run.session->compute(share);
        if (!result)
        {
            const auto error = result.error();
            VIGIL_LOG_ERROR("Computing the operations failed: {}", sortrace::toString(error));
            run.computing = false;
            run.error = toRunError(error);
        }
        else if (*result == sortrace::Progress::Complete)
        {
            run.computing = false;
            const auto loaded = run.playback.load(run.session->getRecording());
            if (!loaded)
            {
                VIGIL_LOG_ERROR("Could not prepare playback for the completed sorting session");
                run.error = RunError::PlaybackFailed;
            }
        }
    }

    if (!computing() && m_Autoplay)
    {
        m_Autoplay = false;
        playAll();
    }
}

void RunController::update(float deltaTime)
{
    if (m_Pending)
    {
        const RunSettings settings = *m_Pending;
        m_Autoplay = m_PendingAutoplay;
        m_Pending.reset();
        start(settings);
    }

    updateComputation();

    for (Run& run : m_Runs)
        if (run.ready()) run.playback.update(deltaTime);
}

void RunController::setDelayMs(float delayMs)
{
    // Called every frame by the application: skip the loop when nothing changed.
    if (delayMs == m_DelayMs)
        return;

    m_DelayMs = delayMs;
    for (Run& run : m_Runs)
        if (run.session)
            run.playback.setDelayMs(delayMs);
}

void RunController::playAll()
{
    if (computing())
    {
        m_Autoplay = true;
        return;
    }

    // Finished runs only restart when the whole group is done; otherwise they wait for the others.
    const bool restart = allFinished();
    for (Run& run : m_Runs)
    {
        if (!run.ready())
            continue;
        if (run.playback.isFinished() && !restart)
            continue;
        run.playback.play();
    }
}

void RunController::pauseAll()
{
    m_Autoplay = false;
    for (Run& run : m_Runs)
        if (run.ready())
            run.playback.pause();
}

void RunController::stopAll()
{
    m_Autoplay = false;
    for (Run& run : m_Runs)
        if (run.ready())
            run.playback.stop();
}

void RunController::stepAll(bool forward)
{
    m_Autoplay = false;
    for (Run& run : m_Runs)
    {
        if (!run.ready())
            continue;
        // Manual steps already leave Stopped by themselves; they only need automatic play halted.
        run.playback.pause();
        if (forward) run.playback.stepForward();
        else         run.playback.stepBackward();
    }
}

void RunController::seekAll(std::size_t step)
{
    if (step == 0)
    {
        stopAll();
        return;
    }

    m_Autoplay = false;
    for (Run& run : m_Runs)
    {
        if (!run.ready())
            continue;

        SortPlayback& playback = run.playback;
        playback.pause();
        const std::size_t target = std::min(step, playback.getTotalOperations());
        while (playback.getCurrentOperationIndex() < target && playback.stepForward()) {}
        while (playback.getCurrentOperationIndex() > target && playback.stepBackward()) {}
    }
}

std::size_t RunController::stepCount() const
{
    std::size_t longest = 0;
    for (const Run& run : m_Runs)
        if (run.ready())
            longest = std::max(longest, run.playback.getTotalOperations());
    return longest;
}

std::size_t RunController::stepIndex() const
{
    std::size_t furthest = 0;
    for (const Run& run : m_Runs)
        if (run.ready())
            furthest = std::max(furthest, run.playback.getCurrentOperationIndex());
    return furthest;
}

bool RunController::computing() const
{
    for (const Run& run : m_Runs)
        if (run.computing)
            return true;
    return false;
}

bool RunController::allReady() const
{
    if (m_Runs.empty())
        return false;
    for (const Run& run : m_Runs)
        if (!run.ready())
            return false;
    return true;
}

bool RunController::anyPlaying() const
{
    for (const Run& run : m_Runs)
        if (run.ready() && run.playback.isPlaying())
            return true;
    return false;
}

bool RunController::allFinished() const
{
    bool any = false;
    for (const Run& run : m_Runs)
    {
        if (!run.ready())
            continue;
        if (!run.playback.isFinished())
            return false;
        any = true;
    }
    return any;
}

} // namespace Sortly
