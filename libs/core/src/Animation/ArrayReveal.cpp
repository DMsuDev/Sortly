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
    if (from.size() != to.size())
        from.clear();

    m_From = std::move(from);
    m_To   = std::move(to);
    m_Head = 0.0f;
    m_End  = 0.0f;
    if (!same && !m_To.empty())
    {
        const auto count = static_cast<float>(m_To.size());
        m_Trail = std::max(kMinTrail, count * kTrailShare);
        m_End   = count + m_Trail;
        m_Speed = m_End / revealSeconds(m_To.size());
    }
    m_Top = highest(m_To);
}

void ArrayReveal::update(float deltaTime)
{
    m_Head = std::min(m_Head + m_Speed * deltaTime, m_End);
}

void ArrayReveal::finish()
{
    m_Head = m_End;
}

float ArrayReveal::shown() const
{
    const auto count = static_cast<float>(m_To.size());
    if (!m_From.empty() || !active())
        return count;
    return std::clamp(m_Head, 1.0f, count);
}

std::optional<std::size_t> ArrayReveal::cursor() const
{
    const auto at = static_cast<std::size_t>(m_Head);
    return active() && at < m_To.size() ? std::optional(at) : std::nullopt;
}

float ArrayReveal::arrival(std::size_t slot) const
{
    return active() ? std::clamp((m_Head - static_cast<float>(slot)) / m_Trail, 0.0f, 1.0f) : 1.0f;
}

float ArrayReveal::value(std::size_t slot) const
{
    const float before = slot < m_From.size() ? m_From[slot] : 0.0f;
    return std::lerp(before, m_To[slot], arrival(slot));
}

float ArrayReveal::glow(std::size_t slot) const
{
    const bool reached = active() && m_Head >= static_cast<float>(slot);
    return reached ? 1.0f - arrival(slot) : 0.0f;
}

std::vector<float> ArrayReveal::visible() const
{
    std::vector<float> values(static_cast<std::size_t>(std::ceil(shown())));
    for (std::size_t slot = 0; slot < values.size(); ++slot)
        values[slot] = value(slot);
    return values;
}

} // namespace Sortly
