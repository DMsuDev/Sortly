// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Kit/Motion.hpp"

#include <algorithm>

namespace Sortly::ui {

namespace {

constexpr float kHoverSeconds = 0.12f;

bool s_Motion = true;

} // namespace

void setMotion(bool enabled)
{
    s_Motion = enabled;
}

float hoverProgress(ImGuiID id, bool hovered)
{
    float&      progress = *ImGui::GetStateStorage()->GetFloatRef(id, 0.0f);
    const float target   = hovered ? 1.0f : 0.0f;
    const float step     = s_Motion ? ImGui::GetIO().DeltaTime / kHoverSeconds : 1.0f;
    progress             = hovered ? std::min(progress + step, target) : std::max(progress - step, target);
    return progress;
}

} // namespace Sortly::ui
