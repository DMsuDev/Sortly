// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Shortcuts.hpp"

#include <array>

namespace Sortly::ui {

namespace {

constexpr auto kKeyBindings = std::to_array<KeyBinding>({
    { .chord = ImGuiKey_Space, .command = AppCommand::TogglePlay, .label = "Space",
      .action = "Play or pause every algorithm", },
    { .chord = ImGuiKey_LeftArrow, .command = AppCommand::StepBack, .label = "Left",
      .action = "Step back", .repeat = true, },
    { .chord = ImGuiKey_RightArrow, .command = AppCommand::StepForward, .label = "Right",
      .action = "Step forward", .repeat = true, },
    { .chord = ImGuiKey_R, .command = AppCommand::ResetAll, .label = "R", .action = "Rebuild the runs" },
    { .chord = ImGuiKey_N, .command = AppCommand::NewArray, .label = "N", .action = "New array" },
    { .chord = ImGuiKey_B, .command = AppCommand::ShowBars, .label = "B", .action = "Bars view" },
    { .chord = ImGuiKey_L, .command = AppCommand::ShowLines, .label = "L", .action = "Lines view" },
    { .chord = ImGuiKey_H, .command = AppCommand::ShowHeatmap, .label = "H", .action = "Heatmap view" },
    { .chord = ImGuiKey_F11, .command = AppCommand::ToggleFullscreen, .label = "F11",
      .action = "Toggle fullscreen", },
    { .chord = ImGuiKey_Z, .command = AppCommand::TogglePreview, .label = "Z", .action = "Toggle preview mode" },
    { .chord = ImGuiKey_Escape, .command = AppCommand::ExitPreview, .label = "Esc", .action = "Leave preview mode" },
    { .chord = ImGuiMod_Ctrl | ImGuiKey_GraveAccent, .command = AppCommand::ToggleConsole, .label = "Ctrl+`",
      .action = "Open or close the console", },
});

} // namespace

std::span<const KeyBinding> keyBindings()
{
    return kKeyBindings;
}

const char* shortcutLabel(AppCommand command)
{
    for (const KeyBinding& binding : kKeyBindings)
        if (binding.command == command)
            return binding.label;
    return "";
}

void postShortcuts(UiState& state)
{
    const bool typing = ImGui::GetIO().WantTextInput;

    for (const KeyBinding& binding : kKeyBindings)
    {
        // F11 types nothing, so it works from a text field too.
        if (typing && binding.command != AppCommand::ToggleFullscreen)
            continue;
        // An open menu or popup closes first; the next press leaves the preview.
        if (binding.chord == ImGuiKey_Escape && ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup))
            continue;

        const ImGuiInputFlags flags = ImGuiInputFlags_RouteGlobal | (binding.repeat ? ImGuiInputFlags_Repeat : 0);
        if (ImGui::Shortcut(binding.chord, flags))
            state.post(binding.command);
    }
}

} // namespace Sortly::ui
