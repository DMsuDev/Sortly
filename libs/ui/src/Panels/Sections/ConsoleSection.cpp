// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sections.hpp"

#include "Sortly/ConsoleLog.hpp"
#include "Sortly/Icons.hpp"
#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Kit/ToolWindow.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>

#include <array>
#include <string>

namespace Sortly {
namespace {

namespace palette = ui::palette;

constexpr float kLevelWidth = 120.0f;

// Design pixels, the first time the console opens in a window of its own.
constexpr ImVec2 kDetachedSize(680.0f, 380.0f);

constexpr std::array kLevels{ vigil::LogLevel::Trace, vigil::LogLevel::Debug, vigil::LogLevel::Info,
                              vigil::LogLevel::Warn,  vigil::LogLevel::Error, vigil::LogLevel::Critical, };

[[nodiscard]] ImVec4 levelColor(vigil::LogLevel level)
{
    using palette::Color;
    if (level >= vigil::LogLevel::Error)
        return palette::getColor(Color::Danger);
    if (level == vigil::LogLevel::Warn)
        return palette::getColor(Color::Warning);
    return palette::getColor(level == vigil::LogLevel::Info ? Color::TextBright : Color::TextDim);
}

// ImGui wants a terminated string, which a string_view does not promise.
[[nodiscard]] std::string levelName(vigil::LogLevel level)
{
    return std::string{ vigil::ToString(level) };
}

// @return True if the view must jump to the newest line.
[[nodiscard]] bool drawToolbar(ConsoleView& view, float height) // Every control of the row is this tall.
{
    if (ui::iconButton(ICON_TRASH "  Clear", ImVec2(0.0f, height),
                       ui::ButtonKind::Secondary, ui::fonts::Body))
        ConsoleLog::instance().clear();

    ImGui::SameLine();
    ImGui::SetNextItemWidth(ui::scaled(kLevelWidth));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(ImGui::GetStyle().FramePadding.x, (height - ImGui::GetFontSize()) * 0.5f));
    const bool choosing = ImGui::BeginCombo("##Level", levelName(view.minLevel).c_str());
    ImGui::PopStyleVar();
    if (choosing)
    {
        for (const vigil::LogLevel level : kLevels)
            if (ImGui::Selectable(levelName(level).c_str(), level == view.minLevel))
                view.minLevel = level;
        ImGui::EndCombo();
    }

    ImGui::SameLine();
    const bool toggled = ui::toggleSwitch("##Follow", "Auto-scroll", view.follow, ImVec2(0.0f, height));
    if (toggled)
        view.follow = !view.follow;
    return toggled && view.follow;
}

void drawLines(const ConsoleView& view, float height, bool jump)
{
    ImGui::BeginChild("##ConsoleLines", ImVec2(0.0f, height), ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_HorizontalScrollbar);
    ConsoleLog::instance().visit([&](const auto& lines) {
        // By index: a line logged meanwhile must not invalidate the loop.
        for (std::size_t i = 0; i < lines.size(); ++i)
        {
            const ConsoleLine& line = lines[i];
            if (line.level < view.minLevel)
                continue;
            const ui::ScopedColor color(ImGuiCol_Text, levelColor(line.level));
            ImGui::TextUnformatted(line.text.data(), line.text.data() + line.text.size());
        }
    });

    // Follows only while already at the bottom, so reading older lines is not interrupted.
    if (view.follow && (jump || ImGui::GetScrollY() >= ImGui::GetScrollMaxY()))
        ImGui::SetScrollHereY(1.0f);
    ImGui::EndChild();
}

} // namespace

void drawConsole(ConsoleView& view, float linesHeight, bool touch)
{
    const bool jump = drawToolbar(view, ui::controlHeight(touch));
    drawLines(view, linesHeight, jump);
}

void drawDetachedConsole(UiState& state)
{
    if (!state.console.detached)
        return;

    const ui::ToolWindow window("Console", state.console.detached, kDetachedSize, state);
    if (window)
        drawConsole(state.console, 0.0f, false);
}

} // namespace Sortly
