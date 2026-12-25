// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Scroll.hpp"
#include "Sortly/Scaling.hpp"

#include <algorithm>

namespace Sortly::ui {

namespace {

// Keeps the scrollbar clear of the panel's border and rounded corners.
constexpr float kEdgeInset = 4.0f;

} // namespace

void beginScrollArea(const char* id, float height, ImGuiWindowFlags flags)
{
    const float width  = ImGui::GetContentRegionAvail().x;
    const float margin = ImGui::GetWindowWidth() - ImGui::GetCursorPosX() - width;
    const float extra  = std::max(ImGui::GetStyle().ScrollbarSize, margin - scaled(kEdgeInset));

    ImGui::SetNextWindowContentSize(ImVec2(width, 0.0f));
    ImGui::BeginChild(id, ImVec2(width + extra, height), ImGuiChildFlags_None, flags);
}

} // namespace Sortly::ui
