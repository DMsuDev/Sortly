// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "DockPanel.hpp"

#include "Sortly/Scaling.hpp"

#include <imgui.h>

namespace Sortly {
namespace {

// Padding around the timeline, in design pixels.
constexpr float kPadX = 10.0f;
constexpr float kPadY = 8.0f;

} // namespace

float DockPanel::preferredHeight(float width, bool compact) const
{
    return ui::Timeline::height(width - ui::scaled(kPadX) * 2.0f, compact) + ui::scaled(kPadY) * 2.0f;
}

void DockPanel::draw(UiContext& ctx)
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ui::scaled(kPadX, kPadY));
    ImGui::BeginChild("##Dock", ImVec2(ctx.width, ctx.height),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();

    const float width = ImGui::GetContentRegionAvail().x;
    m_Mode            = ui::Timeline::mode(width, ctx.compact);
    m_Timeline.draw(ctx.run, ctx.settings, ctx.state, width, ctx.compact);

    ImGui::EndChild();
}

} // namespace Sortly
