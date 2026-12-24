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

/// @brief How many algorithms are shown side by side.
enum class ViewMode
{
    Single,
    Compare2,
    Compare3,
    Compare4,
};

[[nodiscard]] constexpr std::size_t slotCount(ViewMode mode)
{
    switch (mode)
    {
        case ViewMode::Single:   return 1;
        case ViewMode::Compare2: return 2;
        case ViewMode::Compare3: return 3;
        case ViewMode::Compare4: return 4;
    }
    return 1;
}

struct RunSettings
{
    static constexpr int         kMinElements = 16;
    static constexpr int         kMaxElements = 1024;
    static constexpr std::size_t kMaxSlots    = 4;

    // The speed scale of the sortrace web demo.
    static constexpr int kMinSpeed = 1;
    static constexpr int kMaxSpeed = 100;

    // Startup defaults. The view falls back to a narrower one if too few algorithms exist.
    static constexpr ViewMode kDefaultView     = ViewMode::Single;
    static constexpr int      kDefaultElements = 64;

    static_assert(kDefaultElements >= kMinElements && kDefaultElements <= kMaxElements,
                  "kDefaultElements must stay within [kMinElements, kMaxElements]");

    ViewMode view = kDefaultView;

    // Selection order = slot order (slot 0 is the first card). Holds at most capacity() entries.
    std::vector<SortAlgorithmType> algorithms;

    int   elementCount = kDefaultElements;
    int   speed        = 45;   // kMinSpeed..kMaxSpeed, exponential: see stepDelayMs().
    bool  smoothMotion = true; // Bars slide and colors fade instead of jumping.

    ChartSettings chart;

    // Same seed + same element count = same dataset, so every algorithm of a run (and of
    // later runs) is compared on identical input. reshuffle() picks a new one.
    std::uint32_t seed = 0;

    /// @brief Starts in kDefaultView, or the widest view below it that the registered
    /// algorithms allow.
    RunSettings();

    void reshuffle() { seed = std::random_device{}(); }

    [[nodiscard]] std::size_t capacity() const { return slotCount(view); }
    [[nodiscard]] bool        complete() const { return algorithms.size() == capacity(); }
    /// @brief About 8 operations per second at speed 1 and 10,000 at 100, for up to kDefaultElements.
    /// Larger arrays go faster in proportion: they take many more operations to sort.
    [[nodiscard]] float stepDelayMs() const
    {
        const float scale = std::max(1.0f, static_cast<float>(elementCount) / static_cast<float>(kDefaultElements));
        return 125.0f / std::pow(1.075f, static_cast<float>(speed - 1)) / scale;
    }

    /// @brief A view needs as many distinct algorithms as it has slots.
    [[nodiscard]] static bool isViewAvailable(ViewMode mode);

    [[nodiscard]] bool isSelected(SortAlgorithmType type) const;

    /// @brief Checks/unchecks an algorithm. In single view the choice is replaced instead.
    /// @return True if the selection changed.
    bool toggle(SortAlgorithmType type);

    /// @brief Changes the view, dropping the extra selections or filling the free slots
    /// with the first algorithms not yet chosen. Unavailable views are ignored.
    void setView(ViewMode mode);

    /// @brief True if @p other would produce the same runs (speed, motion and chart are not part of it).
    [[nodiscard]] bool sameRunAs(const RunSettings& other) const
    {
        return algorithms == other.algorithms && elementCount == other.elementCount && seed == other.seed;
    }
};

} // namespace Sortly
