// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Animation/ArrayReveal.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Sortly {

namespace {

constexpr float kSecondsPerElement = 0.012f;
constexpr float kMinSeconds        = 0.5f;
constexpr float kMaxSeconds        = 1.2f;

// The trail behind the cursor, as a share of the elements, and its shortest.
constexpr float kTrailShare = 0.08f;
constexpr float kMinTrail   = 2.0f;

[[nodiscard]] float highest(const std::vector<float>& values)
{
    return values.empty() ? 0.0f : std::ranges::max(values);
}

} // namespace

float revealSeconds(std::size_t count)
{
    return std::clamp(kSecondsPerElement * static_cast<float>(count), kMinSeconds, kMaxSeconds);
}

void ArrayReveal::start(std::vector<float> from, std::vector<float> to)
{
    const bool same = from == to;
    m_From    = std::move(from);
    m_To      = std::move(to);
    m_ToTop   = highest(m_To);
    m_FromTop = m_From.empty() ? m_ToTop : highest(m_From); // Appearing elements grow into a fixed scale.
    m_Head    = 0.0f;
    m_End     = 0.0f;
    if (!same && !m_To.empty())
    {
        const auto count = static_cast<float>(total());
        m_Trail = std::max(kMinTrail, count * kTrailShare);
        m_End   = count + m_Trail;
        m_Speed = m_End / revealSeconds(total());
    }
}

void ArrayReveal::update(float deltaTime)
{
    m_Head = std::min(m_Head + m_Speed * deltaTime, m_End);
}

void ArrayReveal::finish()
{
    m_Head = m_End;
}

std::size_t ArrayReveal::total() const
{
    return std::max(m_From.size(), m_To.size());
}

std::size_t ArrayReveal::turn(std::size_t slot) const
{
    return leftward() ? total() - 1 - slot : slot;
}

float ArrayReveal::shown() const
{
    const auto after = static_cast<float>(m_To.size());
    if (!active())
        return after;
    if (leftward())
        return std::clamp(static_cast<float>(total()) - m_Head, after, static_cast<float>(total()));
    return std::clamp(m_Head, std::max(1.0f, static_cast<float>(m_From.size())), after);
}

std::optional<std::size_t> ArrayReveal::cursor() const
{
    const auto at = static_cast<std::size_t>(m_Head);
    if (!active() || at >= total())
        return std::nullopt;
    return leftward() ? total() - 1 - at : at;
}

float ArrayReveal::arrival(std::size_t slot) const
{
    return active() ? std::clamp((m_Head - static_cast<float>(turn(slot))) / m_Trail, 0.0f, 1.0f) : 1.0f;
}

float ArrayReveal::value(std::size_t slot) const
{
    const float before = slot < m_From.size() ? m_From[slot] : 0.0f;
    const float after  = slot < m_To.size() ? m_To[slot] : before; // A surplus element only leaves.
    return std::lerp(before, after, arrival(slot));
}

float ArrayReveal::glow(std::size_t slot) const
{
    const bool reached = active() && m_Head >= static_cast<float>(turn(slot));
    return reached ? 1.0f - arrival(slot) : 0.0f;
}

float ArrayReveal::top() const
{
    if (!active())
        return m_ToTop;

    // Moves from one scale to the other with the cursor, without ever cutting what is on screen.
    float top = std::lerp(m_FromTop, m_ToTop, m_Head / m_End);
    for (const float value : visible())
        top = std::max(top, value);
    return top;
}

std::vector<float> ArrayReveal::visible() const
{
    std::vector<float> values(static_cast<std::size_t>(std::ceil(shown())));
    for (std::size_t slot = 0; slot < values.size(); ++slot)
        values[slot] = value(slot);
    return values;
}

} // namespace Sortly
