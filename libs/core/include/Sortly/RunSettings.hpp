// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/ChartSettings.hpp"
#include "Sortly/SortTypes.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

namespace Sortly {

/// @brief A chosen algorithm and the identity color it keeps while it stays chosen.
struct SelectedAlgorithm
{
    SortAlgorithmType type;
    std::uint8_t      color = 0; ///< 0..kMaxSlots-1.

    bool operator==(const SelectedAlgorithm&) const = default;
};

/// @brief How strong the colored halos and background lights are, whatever the theme.
enum class GlowLevel : std::uint8_t { Subtle, Medium, Intense };

/// @return What a glow's opacity is multiplied by.
[[nodiscard]] constexpr float glowFactor(GlowLevel level)
{
    switch (level)
    {
        case GlowLevel::Subtle:  return 0.45f;
        case GlowLevel::Intense: return 1.9f;
        case GlowLevel::Medium:  break;
    }
    return 1.0f;
}

struct RunSettings
{
    static constexpr int         kMinElements = 16;
    static constexpr int         kMaxElements = 1024;
    static constexpr std::size_t kMaxSlots    = 4;

    // The speed scale of the sortrace web demo.
    static constexpr int kMinSpeed = 1;
    static constexpr int kMaxSpeed = 100;

    // Startup defaults.
    static constexpr std::size_t kDefaultAlgorithms = 1;
    static constexpr int         kDefaultElements   = 64;

    static_assert(kDefaultElements >= kMinElements && kDefaultElements <= kMaxElements,
                  "kDefaultElements must stay within [kMinElements, kMaxElements]");

    // Selection order = card order. Holds 1..kMaxSlots entries.
    std::vector<SelectedAlgorithm> algorithms;

    int   elementCount = kDefaultElements;
    int   speed        = 45;   // kMinSpeed..kMaxSpeed, exponential: see stepDelayMs().
    bool  smoothMotion = true; // Bars slide and colors fade instead of jumping.
    GlowLevel glow = GlowLevel::Medium;

    ChartSettings chart;

    // Same seed + same element count = same dataset, so every algorithm of a run (and of
    // later runs) is compared on identical input. reshuffle() picks a new one.
    std::uint32_t seed = 0;

    /// @brief Starts with the first kDefaultAlgorithms registered ones.
    RunSettings();

    void reshuffle() { seed = std::random_device{}(); }

    [[nodiscard]] bool complete() const { return !algorithms.empty(); }
    [[nodiscard]] bool full() const { return algorithms.size() >= kMaxSlots; }
    /// @brief About 8 operations per second at speed 1 and 10,000 at 100, for up to kDefaultElements.
    /// Larger arrays go faster in proportion: they take many more operations to sort.
    [[nodiscard]] float stepDelayMs() const
    {
        const float scale = std::max(1.0f, static_cast<float>(elementCount) / static_cast<float>(kDefaultElements));
        return 125.0f / std::pow(1.075f, static_cast<float>(speed - 1)) / scale;
    }

    [[nodiscard]] bool isSelected(SortAlgorithmType type) const;

    /// @brief Adds the algorithm, with the first color not in use, or removes it. The last one
    /// stays and a fifth is not added.
    /// @return True if the selection changed.
    bool toggle(SortAlgorithmType type);

    /// @brief True if @p other would produce the same runs (speed, motion and chart are not part of it).
    [[nodiscard]] bool sameRunAs(const RunSettings& other) const
    {
        return algorithms == other.algorithms && elementCount == other.elementCount && seed == other.seed;
    }
};

} // namespace Sortly
