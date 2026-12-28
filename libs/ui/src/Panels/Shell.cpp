// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Shell.hpp"

#include "DockPanel.hpp"
#include "RailPanel.hpp"
#include "Sections/Sections.hpp"
#include "SidebarPanel.hpp"
#include "VisualizationPanel.hpp"

#include "Sortly/Kit/Effects.hpp"
#include "Sortly/Layout/Distribution.hpp"
#include "Sortly/Layout/Metrics.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"

#include <imgui.h>

#include <utility>

namespace Sortly {
namespace {

constexpr float kDockHeight = 52.0f; // Until the playback bar asks for its own, in design pixels.

// Two faint lights behind everything: one from the top left, one from the bottom right.
void drawBackground(const ImVec2& origin, const ImVec2& size)
{
    using ui::palette::Color;
    constexpr float kAlpha = 0.12f;

    ImDrawList& list = *ImGui::GetWindowDrawList();
    list.PushClipRect(origin, ImVec2(origin.x + size.x, origin.y + size.y), false);
    ui::radialLight(list, ImVec2(origin.x + size.x * 0.08f, origin.y), ui::scaled(900.0f, 560.0f),
                    ui::palette::getColor(Color::Accent), kAlpha);
    ui::radialLight(list, ImVec2(origin.x + size.x, origin.y + size.y), ui::scaled(900.0f, 640.0f),
                    ui::palette::getColor(Color::Violet), kAlpha);
    list.PopClipRect();
}

} // namespace

Shell::Shell(std::unique_ptr<IPanel> topBar)
{
    using ui::layout::Region;
    m_Workspace.add(std::move(topBar), { .region = Region::Top, .size = ui::layout::kTopBarHeight });
    m_Workspace.add(std::make_unique<RailPanel>(), { .region = Region::Rail, .size = ui::layout::kRailWidth });
    m_Workspace.add(std::make_unique<SidebarPanel>(),
                    { .region = Region::Left, .size = ui::layout::kSidebarWidth });
    m_Workspace.add(std::make_unique<VisualizationPanel>(), { .region = Region::Fill });

    auto dock = std::make_unique<DockPanel>();
    m_Dock    = dock.get();
    m_Workspace.add(std::move(dock), { .region = Region::Bottom, .size = kDockHeight });
}

void Shell::draw(UiContext& ctx, bool minimized)
{
    if (!minimized)
    {
        drawWorkspace(ctx);
        drawFloating(ctx);
    }
    drawDetachedConsole(ctx.state);
}

void Shell::drawWorkspace(UiContext& ctx)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->Pos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(viewport->Size, ImGuiCond_Always);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f)); // The layout keeps the margins.
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

    constexpr ImGuiWindowFlags kWorkspaceFlags =
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollWithMouse |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBringToFrontOnFocus;

    ImGui::Begin("Sortly Workspace", nullptr, kWorkspaceFlags);
    ImGui::PopStyleVar(2); // Popups and tooltips keep the theme's padding.
    drawBackground(viewport->Pos, viewport->Size);

    m_Workspace.draw(ctx);
    ctx.state.compact = ctx.compact; // Commands run before the next layout.

    ImGui::End();
}

void Shell::drawFloating(UiContext& ctx)
{
    using ui::layout::FlyoutSide;
    using ui::layout::Region;

    // Speed and size need no window of their own once they fit in the playback bar.
    if (ctx.state.section == ui::Section::Playback && m_Dock->mode() == ui::layout::DockMode::Full)
        ctx.state.closeSection();
    // Nor do the algorithms while the column lists them.
    if (ctx.state.section == ui::Section::Algorithms &&
        ui::layout::distributionFor(ctx.compact, ctx.state.sidebarOpen).sidebarAlgorithms)
        ctx.state.closeSection();
    // "More" goes away once the rail has a button for everything, and its window with it.
    if (!ctx.compact && ctx.state.section == ui::Section::Menu &&
        ctx.state.railShown >= ui::sections(ui::layout::distributionFor(ctx.compact, ctx.state.sidebarOpen)).size())
        ctx.state.closeSection();

    const ui::Section open     = ctx.state.section;
    const bool        playback = open == ui::Section::Playback;
    const bool        animate  = ctx.settings.smoothMotion;

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const auto           room     = m_Workspace.rect(Region::Fill);
    const float          topBar   = m_Workspace.rect(Region::Top).h;

    // Compact, the sections rise as a sheet that dims all but the top bar.
    const ui::Flyout::Place sections =
        ctx.compact ? ui::Flyout::Place{ .side   = FlyoutSide::Bottom,
                                         .bounds = { .x = viewport->Pos.x,
                                                     .y = viewport->Pos.y + topBar,
                                                     .w = viewport->Size.x,
                                                     .h = viewport->Size.y - topBar, },
                                         .veil   = true, }
                    : ui::Flyout::Place{ .side    = FlyoutSide::Left,
                                         .bounds  = room,
                                         .anchorY = ctx.state.anchorY,
                                         .width   = ui::scaled(sectionWidth(open)), };
    const ui::Flyout::Place settings{
        .side   = FlyoutSide::Up,
        .bounds = room,
        .width  = ui::scaled(sectionWidth(ui::Section::Playback)),
    };

    const auto content = [&ctx](int page) {
        UiContext inner = ctx;
        inner.width     = ImGui::GetContentRegionAvail().x;
        drawSection(static_cast<ui::Section>(page), inner);
    };

    if (m_Sections.draw(playback ? 0 : static_cast<int>(open), sections, animate, content))
        ctx.state.closeSection();
    if (m_Playback.draw(playback ? static_cast<int>(open) : 0, settings, animate, content))
        ctx.state.closeSection();
}

} // namespace Sortly
