// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Model/Run.hpp"
#include "Sortly/RunSettings.hpp"
#include "Sortly/SessionManager.hpp"

#include <functional>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace Sortly {

/// @brief UI-independent run logic: creates one session per selected algorithm (all on the
/// same data), computes their operations cooperatively (time-budgeted) and drives their
/// playback together. It owns the sessions.
class RunController
{
public:
    using SessionFactory = std::function<SessionResult(SortAlgorithmType, const RunSettings&)>;

    explicit RunController(SessionFactory factory) : m_Factory(std::move(factory)) {}

    /// @brief Queues a new run. It is applied at the start of the next update(), so the
    /// sessions never change underneath panels that are mid-frame.
    /// @param autoplay Start playing as soon as every timeline is ready.
    void requestStart(const RunSettings& settings, bool autoplay = false)
    {
        m_Pending = settings;
        m_PendingAutoplay = autoplay;
    }

    void update(float deltaTime);

    /// @brief Applies to the current runs and to the ones created later.
    void setDelayMs(float delayMs);

    // Global playback controls: they act on every ready run at once.
    void playAll();
    void pauseAll();
    void stopAll();
    void stepAll(bool forward);
    /// @brief Takes every run to @p step, or to its end if it is shorter, and leaves it paused there.
    /// Step 0 is the same as stopAll().
    void seekAll(std::size_t step);

    /// @brief Length of the shared timeline: that of the longest ready run.
    [[nodiscard]] std::size_t stepCount() const;
    /// @brief Where the shared timeline is: the position of the run furthest along.
    [[nodiscard]] std::size_t stepIndex() const;

    [[nodiscard]] std::span<const Run> runs() const { return m_Runs; }

    /// @brief True if the current runs were built from settings equivalent to @p settings.
    [[nodiscard]] bool matches(const RunSettings& settings) const
    {
        return m_Applied && m_Applied->sameRunAs(settings);
    }

    /// @brief True if playback controls would act: there are runs and they match @p settings.
    [[nodiscard]] bool canDrive(const RunSettings& settings) const
    {
        return !m_Runs.empty() && settings.complete() && matches(settings);
    }

    [[nodiscard]] bool computing()   const;
    [[nodiscard]] bool allReady()    const;
    [[nodiscard]] bool anyPlaying()  const;
    [[nodiscard]] bool allFinished() const;

private:
    void start(const RunSettings& settings);
    void updateComputation();

    SessionFactory m_Factory;
    std::vector<Run> m_Runs;

    std::optional<RunSettings> m_Applied; // The settings that were last applied to create the current runs.
    std::optional<RunSettings> m_Pending; // The settings that are queued to be applied at the next update().

    bool m_PendingAutoplay = false; // Whether to start playing automatically once the pending run is applied.
    bool m_Autoplay = false;        // Applies once the timelines finish building.
    float m_DelayMs = 32.0f;        // Delay between operations in milliseconds.
};

} // namespace Sortly
