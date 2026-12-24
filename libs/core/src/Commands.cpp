// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Commands.hpp"
#include "Sortly/RunController.hpp"

namespace Sortly {

bool applyRunCommand(AppCommand command, RunSettings& settings, RunController& run)
{
    const auto rebuild = [&] {
        if (settings.complete())
            run.requestStart(settings);
    };
    // Playback only acts on runs that match what the screen says is selected.
    const bool drive = run.canDrive(settings);

    switch (command)
    {
        case AppCommand::TogglePlay:
            if (run.anyPlaying())
                run.pauseAll();
            else if (drive)
                run.playAll();
            return true;
        case AppCommand::Play:
            if (drive)
                run.playAll();
            return true;
        case AppCommand::Pause:
            run.pauseAll();
            return true;
        case AppCommand::Stop:
            if (drive)
                run.stopAll();
            return true;
        case AppCommand::StepBack:
            if (drive)
                run.stepAll(false);
            return true;
        case AppCommand::StepForward:
            if (drive)
                run.stepAll(true);
            return true;
        case AppCommand::ResetAll:
            rebuild();
            return true;
        case AppCommand::NewArray:
            settings.reshuffle();
            rebuild();
            return true;
        case AppCommand::ToggleSmoothMotion:
            settings.smoothMotion = !settings.smoothMotion;
            return true;
        case AppCommand::ShowBars:
            settings.chart.view = ChartView::Bars;
            return true;
        case AppCommand::ShowLines:
            settings.chart.view = ChartView::Lines;
            return true;
        case AppCommand::ShowHeatmap:
            settings.chart.view = ChartView::Heatmap;
            return true;

        case AppCommand::None:
        case AppCommand::Seek: // Carries its step in Command::arg.
        case AppCommand::TogglePreview:
        case AppCommand::ExitPreview:
        case AppCommand::NextTheme:
        case AppCommand::ApplyTheme:
        case AppCommand::ToggleFullscreen:
        case AppCommand::Minimize:
        case AppCommand::ToggleMaximize:
        case AppCommand::Exit:
        case AppCommand::ImportTheme:
        case AppCommand::MinimizeWindow:
        case AppCommand::ToggleAbout:
        case AppCommand::ToggleConsole:
        case AppCommand::ToggleShortcuts:
            break;
    }
    return false;
}

} // namespace Sortly
