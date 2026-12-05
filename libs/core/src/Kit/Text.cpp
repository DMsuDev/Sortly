// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Text.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <cstddef>

namespace Sortly::ui {

std::string formatCount(std::uint64_t value)
{
    std::string digits = std::to_string(value);
    for (std::size_t i = digits.size(); i > 3; i -= 3)
        digits.insert(i - 3, ",");
    return digits;
}

void centeredText(const char* text, const ImVec4& color, ImFont* font)
{
    if (!text || !*text)
        return;

    const ScopedFont scopedFont(font);
    const float offset = (ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(text).x) * 0.5f;
    if (offset > 0.0f)
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offset);
    ImGui::TextColored(color, "%s", text);
}

void rightAlignedText(std::string_view text, const ImVec4& color)
{
    if (text.empty())
        return;

    const char* begin = text.data();
    const char* end   = begin + text.size();

    const float offset = ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(begin, end).x;
    if (offset > 0.0f)
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offset);
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    ImGui::TextUnformatted(begin, end);
    ImGui::PopStyleColor();
}

void rightAlignedOnLine(std::string_view text, const ImVec4& color)
{
    if (text.empty())
        return;

    const char* begin = text.data();
    const char* end   = begin + text.size();

    ImGui::SameLine(ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(begin, end).x);
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    ImGui::TextUnformatted(begin, end);
    ImGui::PopStyleColor();
}

void sectionLabel(const char* icon, const char* label)
{
    const ScopedFont font(fonts::Label);
    ImGui::TextColored(palette::getColor(palette::Color::Accent), "%s", icon);
    ImGui::SameLine(0.0f, scaled(8.0f));
    ImGui::TextColored(palette::getColor(palette::Color::Muted), "%s", label);
}

} // namespace Sortly::ui
