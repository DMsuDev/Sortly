// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Text.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <cstddef>

namespace Sortly::ui {

namespace {

ImVec2 calcTextSize(std::string_view text) noexcept
{
    if (text.empty())
        return { 0.0f, 0.0f };
    return ImGui::CalcTextSize(text.data(), text.data() + text.size());
}

void drawUnformattedColored(std::string_view text, const ImVec4& color)
{
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    ImGui::TextUnformatted(text.data(), text.data() + text.size());
    ImGui::PopStyleColor();
}

} // namespace

void centeredText(std::string_view text, const ImVec4& color, ImFont* font)
{
    if (text.empty())
        return;

    const ScopedFont scopedFont(font);
    const float offset = (ImGui::GetContentRegionAvail().x - calcTextSize(text).x) * 0.5f;
    if (offset > 0.0f)
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offset);
    drawUnformattedColored(text, color);
}

void rightAlignedText(std::string_view text, const ImVec4& color)
{
    if (text.empty())
        return;

    const float offset = ImGui::GetContentRegionAvail().x - calcTextSize(text).x;
    if (offset > 0.0f)
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offset);
    drawUnformattedColored(text, color);
}

void rightAlignedOnLine(std::string_view text, const ImVec4& color)
{
    if (text.empty())
        return;

    ImGui::SameLine(ImGui::GetContentRegionMax().x - calcTextSize(text).x);
    drawUnformattedColored(text, color);
}

void sectionLabel(std::string_view icon, std::string_view label)
{
    const ScopedFont font(fonts::Label);
    if (!icon.empty())
    {
        drawUnformattedColored(icon, palette::getColor(palette::Color::Accent));
        ImGui::SameLine(0.0f, scaled(8.0f));
    }
    if (!label.empty())
        drawUnformattedColored(label, palette::getColor(palette::Color::Muted));
}

} // namespace Sortly::ui
