// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <string>

namespace Sortly {

class RunController;
struct RunSettings;

/// @brief Everything a button or a key can ask the application to do.
enum class AppCommand
{
    None,
    TogglePlay,
    Play,
    Pause,
    Stop,
    StepBack,
    StepForward,
    Seek,               ///< Command::arg is the step of the timeline to go to.
    ResetAll,           ///< Rebuild the runs from the current settings.
    NewArray,
    ToggleSmoothMotion,
    ShowBars,
    ShowLines,
    ShowHeatmap,
    TogglePreview,      ///< Preview mode shows only the header and the charts.
    ToggleConsole,
    ToggleShortcuts,
    ToggleAbout,
    ExitPreview,
    NextTheme,
    ApplyTheme,         ///< Command::arg is the theme name.
    ImportTheme,        ///< Ask for a theme file and add it.
    ToggleFullscreen,
    Minimize,
    ToggleMaximize,
    Exit,
    MinimizeWindow,     ///< Command::arg is the id of the window's viewport.
};

struct Command
{
    AppCommand  id = AppCommand::None;
    std::string arg;
};

/// @brief Runs a command that only touches the runs or their settings.
/// @return False if @p command is about the window or the theme, which the application handles.
bool applyRunCommand(AppCommand command, RunSettings& settings, RunController& run);

} // namespace Sortly
