// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sections.hpp"

#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <sortrace/algorithms/registry.hpp>

#include <imgui.h>

#include <algorithm>
#include <string>

namespace Sortly::sections {

namespace {

// Design pixels.
constexpr float kRowHeight = 38.0f;

} // namespace

void algorithms(UiContext& ctx)
{
    RunSettings& settings = ctx.settings;
    {
        const ui::ScopedFont font(ui::fonts::Label);
        ImGui::TextColored(ui::palette::getColor(ui::palette::Color::Muted), "%zu / %zu selected",
                           settings.algorithms.size(), RunSettings::kMaxSlots);
    }

    const float height  = std::max(ui::scaled(kRowHeight), ui::controlHeight(ctx.compact));
    bool        changed = false;
    for (const auto& info : sortrace::algorithms())
    {
        const auto found    = std::ranges::find(settings.algorithms, info.type, &SelectedAlgorithm::type);
        const bool selected = found != settings.algorithms.end();
        // A full selection must be released before another algorithm can join.
        ImGui::BeginDisabled(!selected && settings.full());
        const std::string name(info.meta.name);
        if (ui::chip(name.c_str(), info.meta.complexity, selected,
                     ui::palette::getSlotColor(selected ? found->color : 0), ImVec2(-1.0f, height)))
            changed |= settings.toggle(info.type);
        ImGui::EndDisabled();
    }

    // The workspace always shows what is selected: changing it rebuilds the runs, ready to play.
    if (changed)
        ctx.state.post(AppCommand::ResetAll);
}

} // namespace Sortly::sections
