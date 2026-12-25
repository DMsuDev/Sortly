// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sections.hpp"

#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Shortcuts.hpp"
#include "Sortly/System.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>

#include <string_view>

namespace Sortly::sections {

namespace {

namespace palette = ui::palette;

// Design pixels.
constexpr float kAboutColumn = 80.0f;

void aboutRow(const char* label, std::string_view value)
{
    ImGui::TextColored(palette::getColor(palette::Color::Muted), "%s", label);
    ImGui::SameLine(ui::scaled(kAboutColumn));
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextUnformatted(value.data(), value.data() + value.size());
    ImGui::PopTextWrapPos();
}

} // namespace

void shortcuts(UiContext& ctx)
{
    if (!ImGui::BeginTable("##Keys", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp))
        return;

    ImGui::TableSetupColumn("Keys", ImGuiTableColumnFlags_WidthStretch, 1.0f);
    ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthStretch, 2.5f);
    for (const ui::KeyBinding& binding : ui::keyBindings())
    {
        if (binding.command == AppCommand::ToggleFullscreen && !ctx.canFullscreen)
            continue;
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextColored(palette::getColor(palette::Color::Accent), "%s", binding.label);
        ImGui::TableNextColumn();
        ImGui::TextWrapped("%s", binding.action);
    }
    ImGui::EndTable();
}

void about(UiContext& ctx)
{
    {
        const ui::ScopedFont font(ui::fonts::Title);
        ImGui::TextUnformatted("Sortly");
    }
    ImGui::TextDisabled("Sorting algorithm visualizer");
    ImGui::Separator();
    aboutRow("Version", System::getSortlyVersion().to_string());
    aboutRow("System", ctx.systemName);
    aboutRow("Renderer", System::getGLRenderer());
    aboutRow("OpenGL", System::getGLVersion().to_string());
}

} // namespace Sortly::sections
