// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Theme/ThemeSnapshot.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Sortly::ui {

namespace {

ImVec2 blend(const ImVec2& a, const ImVec2& b, float t)
{
    return { std::lerp(a.x, b.x, t), std::lerp(a.y, b.y, t) };
}

ImVec4 blend(const ImVec4& a, const ImVec4& b, float t)
{
    // Alpha below zero means "automatic" (ImPlot): a marker, so blending it gives invalid colors.
    if (a.w < 0.0f || b.w < 0.0f)
        return b;
    return { std::lerp(a.x, b.x, t), std::lerp(a.y, b.y, t), std::lerp(a.z, b.z, t), std::lerp(a.w, b.w, t) };
}

ThemeSnapshot::StyleValue blend(const ThemeSnapshot::StyleValue& a, const ThemeSnapshot::StyleValue& b, float t)
{
    if (const auto *from = std::get_if<float>(&a), *to = std::get_if<float>(&b); from && to)
        return std::lerp(*from, *to, t);
    if (const auto *from = std::get_if<ImVec2>(&a), *to = std::get_if<ImVec2>(&b); from && to)
        return blend(*from, *to, t);
    return b;
}

// Blends the entries both maps have; the rest keep the value of the target.
template <typename Sections>
void blendSections(const Sections& from, Sections& to, float t)
{
    for (auto& [section, values] : to)
    {
        const auto source = from.find(section);
        if (source == from.end())
            continue;

        for (auto& [key, value] : values)
            if (const auto old = source->second.find(key); old != source->second.end())
                value = blend(old->second, value, t);
    }
}

} // namespace

ThemeSnapshot mix(const ThemeSnapshot& from, const ThemeSnapshot& to, float t)
{
    ThemeSnapshot result = to;
    blendSections(from.colors, result.colors, t);
    blendSections(from.styles, result.styles, t);
    return result;
}

ThemeTransition::ThemeTransition(ThemeSnapshot from, ThemeSnapshot to, float seconds)
    : m_From(std::move(from)), m_To(std::move(to)), m_Seconds(seconds)
{}

ThemeSnapshot ThemeTransition::advance(float deltaTime)
{
    m_Elapsed += deltaTime;
    const float x = std::clamp(m_Elapsed / m_Seconds, 0.0f, 1.0f);
    return mix(m_From, m_To, x * x * (3.0f - 2.0f * x)); // Smoothstep.
}

} // namespace Sortly::ui
