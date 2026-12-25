// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Overlay.hpp"
#include "Sortly/Kit/Effects.hpp"
#include "Sortly/Layout/Metrics.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"

#include <imgui_internal.h>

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

// Around the current window, which is an overlay.
void drawOverlayShadow()
{
    ImDrawList&  list = *ImGui::GetWindowDrawList();
    const ImVec2 min  = ImGui::GetWindowPos();
    const ImVec2 max(min.x + ImGui::GetWindowWidth(), min.y + ImGui::GetWindowHeight());
    list.PushClipRectFullScreen();
    dropShadow(list, min, max, scaled(10.0f), scaled(18.0f), scaled(6.0f));
    list.PopClipRect();
}

} // namespace

bool beginTooltip()
{
    pushOverlayStyle();
    const bool open = ImGui::BeginTooltip();
    popOverlayStyle();
    if (open)
        drawOverlayShadow();
    return open;
}

bool beginPopup(const char* id)
{
    pushOverlayStyle();
    const bool open = ImGui::BeginPopup(id);
    popOverlayStyle();
    if (open)
        drawOverlayShadow();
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

void drawNotice(std::string_view text, float& secondsLeft)
{
    if (secondsLeft <= 0.0f || text.empty())
        return;
    secondsLeft -= ImGui::GetIO().DeltaTime;

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const float top = scaled(layout::kTopBarHeight + layout::kContentMargin);
    ImGui::SetNextWindowPos(ImVec2(viewport->Pos.x + viewport->Size.x * 0.5f, viewport->Pos.y + top),
                            ImGuiCond_Always, ImVec2(0.5f, 0.0f));
    ImGui::SetNextWindowViewport(viewport->ID);

    pushOverlayStyle();
    ImGui::Begin("##Notice", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);
    popOverlayStyle();
    ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
    drawOverlayShadow();
    ImGui::TextUnformatted(text.data(), text.data() + text.size());
    ImGui::End();
}

} // namespace Sortly::ui
