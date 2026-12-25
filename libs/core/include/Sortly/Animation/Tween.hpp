// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <algorithm>

namespace Sortly::animation {

/// @brief Fast at first, slow at the end. @param t Progress; outside 0..1 it is clamped.
[[nodiscard]] constexpr float easeOut(float t)
{
    const float rest = 1.0f - std::clamp(t, 0.0f, 1.0f);
    return 1.0f - rest * rest * rest * rest;
}

/// @brief A value that glides to its target in a given time. A new target starts from wherever it
/// is, so changing course halfway does not jump.
class Tween
{
public:
    void jump(float value)
    {
        m_From = m_To = m_Value = value;
        m_Elapsed = m_Seconds = 0.0f;
    }

    /// @brief Heads for @p target. Asking for the one it already has does not start over.
    void start(float target, float seconds)
    {
        if (seconds <= 0.0f)
        {
            jump(target);
            return;
        }
        if (target == m_To)
            return;

        m_From    = m_Value;
        m_To      = target;
        m_Elapsed = 0.0f;
        m_Seconds = seconds;
    }

    float update(float deltaTime)
    {
        if (done())
            return m_Value;

        m_Elapsed += deltaTime;
        m_Value = done() ? m_To : m_From + (m_To - m_From) * easeOut(m_Elapsed / m_Seconds);
        return m_Value;
    }

    [[nodiscard]] float value() const { return m_Value; }
    [[nodiscard]] float target() const { return m_To; }
    [[nodiscard]] bool  done() const { return m_Elapsed >= m_Seconds; }

private:
    float m_From    = 0.0f;
    float m_To      = 0.0f;
    float m_Value   = 0.0f;
    float m_Elapsed = 0.0f;
    float m_Seconds = 0.0f;
};

} // namespace Sortly::animation
