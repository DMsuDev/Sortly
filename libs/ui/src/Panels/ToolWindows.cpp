// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "ToolWindows.hpp"

#include "Sortly/Icons.hpp"
#include "Sortly/Kit/Buttons.hpp"
#include "Sortly/Kit/Scoped.hpp"
#include "Sortly/Kit/Text.hpp"
#include "Sortly/Kit/ToolWindow.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Shortcuts.hpp"
#include "Sortly/System.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/ThemeManager.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>

#include <string>

namespace Sortly {
namespace {

namespace palette = ui::palette;

constexpr ImVec2 kSettingsSize(420.0f, 330.0f);
constexpr ImVec2 kShortcutsSize(440.0f, 280.0f);
constexpr ImVec2 kAboutSize(440.0f, 250.0f);
constexpr float  kSectionGap = 10.0f;
constexpr float  kAboutColumn = 100.0f;

// The speed is a plain value, so the slider writes it; everything else goes through commands.
void drawSettingsWindow(RunSettings& settings, UiState& state)
{
    const ui::ToolWindow window("Settings", state.settingsOpen, kSettingsSize, state);
    if (!window)
        return;

    ui::sectionLabel(ICON_GAUGE, "ANIMATION");
    ImGui::Spacing();
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::SliderFloat("##Speed", &settings.speed, RunSettings::kMinSpeed, RunSettings::kMaxSpeed, "%.2gx",
                       ImGuiSliderFlags_Logarithmic);
    if (ui::toggleSwitch("##Smooth", "Smooth bar motion", settings.smoothMotion))
        state.post(AppCommand::ToggleSmoothMotion);

    ImGui::Dummy(ImVec2(0.0f, ui::scaled(kSectionGap)));
    ui::sectionLabel(ICON_PALETTE, "THEME");
    ImGui::Spacing();
    ImGui::SetNextItemWidth(-1.0f);
    const std::string& current = ui::ThemeManager::getCurrentThemeName();
    if (ImGui::BeginCombo("##Theme", current.c_str()))
    {
        for (const std::string& name : ui::ThemeManager::getThemeNames())
            if (ImGui::Selectable(name.c_str(), name == current))
                state.post(AppCommand::ApplyTheme, name);
        ImGui::EndCombo();
    }
    if (ui::iconButton(ICON_IMPORT "  Import theme...", ImVec2(-1.0f, ui::compactButtonHeight()),
                       ui::ButtonKind::Secondary, ui::fonts::Body))
        state.post(AppCommand::ImportTheme);
}

void drawShortcutsWindow(UiState& state, bool canFullscreen)
{
    const ui::ToolWindow window("Keyboard shortcuts", state.shortcutsOpen, kShortcutsSize, state);
    if (!window || !ImGui::BeginTable("##Keys", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp))
        return;

    ImGui::TableSetupColumn("Keys", ImGuiTableColumnFlags_WidthStretch, 1.0f);
    ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthStretch, 2.5f);
    for (const ui::KeyBinding& binding : ui::keyBindings())
    {
        if (binding.command == AppCommand::ToggleFullscreen && !canFullscreen)
            continue;
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextColored(palette::getColor(palette::Color::Accent), "%s", binding.label);
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(binding.action);
    }
    ImGui::EndTable();
}

void drawAboutRow(const char* label, std::string_view value)
{
    ImGui::TextColored(palette::getColor(palette::Color::Muted), "%s", label);
    ImGui::SameLine(ui::scaled(kAboutColumn));
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextUnformatted(value.data(), value.data() + value.size());
    ImGui::PopTextWrapPos();
}

void drawAboutWindow(UiState& state, std::string_view system)
{
    const ui::ToolWindow window("About Sortly", state.aboutOpen, kAboutSize, state);
    if (!window)
        return;

    {
        const ui::ScopedFont font(ui::fonts::Title);
        ImGui::TextUnformatted("Sortly");
    }
    ImGui::TextDisabled("Sorting algorithm visualizer");
    ImGui::Separator();
    drawAboutRow("Version", System::getSortlyVersion().to_string());
    drawAboutRow("System", system);
    drawAboutRow("Renderer", System::getGLRenderer());
    drawAboutRow("OpenGL", System::getGLVersion().to_string());
}

} // namespace

void drawToolWindows(RunSettings& settings, UiState& state, bool canFullscreen, std::string_view system)
{
    if (state.settingsOpen)
        drawSettingsWindow(settings, state);
    if (state.shortcutsOpen)
        drawShortcutsWindow(state, canFullscreen);
    if (state.aboutOpen)
        drawAboutWindow(state, system);
}

} // namespace Sortly
