// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Overlay.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"

#include <cstdarg>

namespace Sortly::ui {

namespace {

void pushOverlayStyle()
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,    scaled(12.0f, 9.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,   scaled(10.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding,    scaled(10.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, scaled(1.0f));
    ImGui::PushStyleColor(ImGuiCol_Border, palette::withAlpha(palette::getColor(palette::Color::Accent), 0.30f));
}

void popOverlayStyle()
{
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(4);
}

} // namespace

bool beginTooltip()
{
    pushOverlayStyle();
    const bool open = ImGui::BeginTooltip();
    popOverlayStyle();
    return open;
}

bool beginPopup(const char* id)
{
    pushOverlayStyle();
    const bool open = ImGui::BeginPopup(id);
    popOverlayStyle();
    return open;
}

void setTooltip(std::string_view text)
{
    if (text.empty() || !beginTooltip())
        return;

    ImGui::PushTextWrapPos(scaled(280.0f));
    ImGui::TextUnformatted(text.data(), text.data() + text.size());
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

void setTooltip(const char* fmt, ...)
{
    if (!beginTooltip())
        return;

    ImGui::PushTextWrapPos(scaled(280.0f));
    va_list args;
    va_start(args, fmt);
    ImGui::TextV(fmt, args);
    va_end(args);
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

} // namespace Sortly::ui
