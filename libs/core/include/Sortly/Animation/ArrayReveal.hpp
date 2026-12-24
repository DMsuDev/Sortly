// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <optional>
#include <vector>

namespace Sortly {

/// @brief The pass that brings new data into a chart: a cursor crosses it and leaves the new values
/// behind, each one growing into place. It runs from left to right, adding elements if there are more
/// than before, and from right to left if there are fewer, taking the surplus away first.
class ArrayReveal
{
public:
    /// @param from What the chart shows now. Empty: the elements appear one by one.
    /// @param to   What it has to end up showing. Equal to @p from: nothing to animate.
    void start(std::vector<float> from, std::vector<float> to);
    void update(float deltaTime);
    /// @brief Jumps to the final data.
    void finish();

    [[nodiscard]] bool        active() const { return m_Head < m_End; }
    [[nodiscard]] std::size_t size() const { return m_To.size(); } ///< Elements it ends with.
    /// @brief How many elements the view spans, with decimals while one is coming in or leaving.
    [[nodiscard]] float shown() const;
    /// @brief The element being reached; nothing once the pass has crossed them all.
    [[nodiscard]] std::optional<std::size_t> cursor() const;
    [[nodiscard]] float value(std::size_t slot) const;
    /// @brief 1 as the cursor reaches the element and back to 0 as it moves on.
    [[nodiscard]] float glow(std::size_t slot) const;
    /// @brief The value the top of the chart stands for.
    [[nodiscard]] float top() const;
    /// @brief The values on screen right now, which is where the next pass starts from.
    [[nodiscard]] std::vector<float> visible() const;

private:
    [[nodiscard]] std::size_t total() const;   // Elements the pass crosses.
    [[nodiscard]] bool        leftward() const { return m_From.size() > m_To.size(); }
    [[nodiscard]] std::size_t turn(std::size_t slot) const; // When the cursor gets there, counted in elements.
    // 0 before the cursor reaches the element, 1 once it has its new value.
    [[nodiscard]] float arrival(std::size_t slot) const;

    std::vector<float> m_From;
    std::vector<float> m_To;
    float m_Head  = 0.0f; // Position of the cursor, in elements.
    float m_End   = 0.0f; // Where it has passed every element and its trail.
    float m_Trail = 1.0f; // Elements it takes a value to get into place.
    float m_Speed = 0.0f; // Elements per second.
    float m_FromTop = 0.0f; // Largest value before and after, for the scale.
    float m_ToTop   = 0.0f;
};

/// @brief How long a pass over @p count elements lasts: 12 ms each, between 0.5 and 1.2 s.
[[nodiscard]] float revealSeconds(std::size_t count);

} // namespace Sortly
