// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "DockPanel.hpp"

#include "Sortly/Kit/Cards.hpp"
#include "Sortly/Layout/Distribution.hpp"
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
    ui::beginPanel("##Dock", ImVec2(ctx.width, ctx.height), ui::scaled(kPadX, kPadY));

    const float width = ImGui::GetContentRegionAvail().x;
    const bool  array = !ui::layout::distributionFor(ctx.compact, ctx.state.sidebarOpen).sidebarArray;
    m_Mode            = ui::Timeline::mode(width, ctx.compact, array);
    m_Timeline.draw(ctx.run, ctx.settings, ctx.state, width, ctx.compact, array);

    ImGui::EndChild();
}

} // namespace Sortly
