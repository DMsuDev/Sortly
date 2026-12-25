// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/SortTypes.hpp"

#include <memory>
#include <string_view>

namespace Sortly {

/// @brief Why a run has no usable timeline. Wording is the UI's business, not the model's.
enum class RunError
{
    None,
    NoAlgorithm,     // The factory has no algorithm for the requested type.
    NoData,          // The dataset is empty.
    TooLarge,        // Too many elements for the algorithm.
    AlgorithmFailed, // The algorithm threw while loading or stepping.
    PlaybackFailed,  // The computed operations could not be loaded into the playback.
    Unknown,          // The session could not be created for another reason.
};

[[nodiscard]] constexpr std::string_view toString(RunError error) noexcept
{
    switch (error)
    {
        case RunError::None:             return "None";
        case RunError::NoAlgorithm:      return "NoAlgorithm";
        case RunError::NoData:           return "NoData";
        case RunError::TooLarge:         return "TooLarge";
        case RunError::AlgorithmFailed:  return "AlgorithmFailed";
        case RunError::PlaybackFailed:   return "PlaybackFailed";
        case RunError::Unknown:          return "Unknown";
    }
    return "Unknown";
}

/// @brief One algorithm of a run: its session plus the state of building its timeline.
struct Run
{
    SortAlgorithmType type  = SortAlgorithmType::BubbleSort;
    std::uint8_t      color = 0; ///< Identity color of its card, timeline mark and results.
    std::unique_ptr<SortSession> session;
    SortPlayback                 playback; // Loaded from the session's recording once it is complete.

    bool computing = false;
    RunError error = RunError::None;

    /// @brief Timeline built and loaded: statistics are final and playback can be used.
    [[nodiscard]] bool ready() const
    {
        return session && !computing && error == RunError::None && playback.isLoaded();
    }

    /// @brief Current data of the run, or the raw input if the playback is not loaded.
    /// @return A span of the current sort values.
    [[nodiscard]] std::span<const SortValue> currentData() const
    {
        if (playback.isLoaded())
            return playback.getData();

        return session ? session->getData() : std::span<const SortValue>{};
    }
};

} // namespace Sortly
