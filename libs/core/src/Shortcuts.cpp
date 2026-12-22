// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Shortcuts.hpp"

#include <array>

namespace Sortly::ui {

namespace {

constexpr auto kKeyBindings = std::to_array<KeyBinding>({
    { .chord = ImGuiKey_Space,      .command = AppCommand::TogglePlay,       .label = "Space" },
    { .chord = ImGuiKey_LeftArrow,  .command = AppCommand::StepBack,         .label = "Left",  .repeat = true },
    { .chord = ImGuiKey_RightArrow, .command = AppCommand::StepForward,      .label = "Right", .repeat = true },
    { .chord = ImGuiKey_R,          .command = AppCommand::ResetAll,         .label = "R" },
    { .chord = ImGuiKey_N,          .command = AppCommand::NewArray,         .label = "N" },
    { .chord = ImGuiKey_F11,        .command = AppCommand::ToggleFullscreen, .label = "F11" },
    { .chord = ImGuiKey_Z,          .command = AppCommand::TogglePreview,    .label = "Z" },
    { .chord = ImGuiKey_Escape,     .command = AppCommand::ExitPreview,      .label = "Esc" },
    { .chord = ImGuiMod_Ctrl | ImGuiKey_GraveAccent,
      .command = AppCommand::ToggleConsole, .label = "Ctrl+`" },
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
