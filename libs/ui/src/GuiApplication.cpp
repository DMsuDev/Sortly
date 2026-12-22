// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/GuiApplication.hpp"
#include "Sortly/Kit/Overlay.hpp"
#include "Sortly/ConsoleLog.hpp"
#include "Sortly/Icons.hpp"
#include "Sortly/Layout/Metrics.hpp"
#include "Sortly/Platform.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/Shortcuts.hpp"
#include "Sortly/System.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/ThemeManager.hpp"
#include "Sortly/Theme/UiTextures.hpp"

#include "Panels/ConsoleWindow.hpp"
#include "Panels/ControlsPanel.hpp"
#include "Panels/SummaryPanel.hpp"
#include "Panels/ToolWindows.hpp"
#include "Panels/TopBarPanel.hpp"
#include "Panels/VisualizationPanel.hpp"

#include <imgui.h>

#include <foundry/memory/scope_guard.h>
#include <vigil/crash_guard.h>
#include <vigil/logging/log_system.h>

#include <algorithm>
#include <exception>
#include <format>
#include <string>

namespace Sortly {

namespace {

[[nodiscard]] std::string_view themeErrorText(ui::ThemeError error)
{
    switch (error)
    {
        case ui::ThemeError::Unreadable:  return "That file cannot be read, or it is larger than 1 MB.";
        case ui::ThemeError::NotATheme:   return "That file is not a Sortly theme.";
        case ui::ThemeError::BadName:     return "That theme's name cannot be used as a file name.";
        case ui::ThemeError::BuiltIn:     return "Built-in themes cannot be replaced.";
        case ui::ThemeError::MissingBase: return "The theme this one is based on is missing.";
    }
    return "That theme cannot be imported.";
}

constexpr int         kWindowWidth   = 1440;
constexpr int         kWindowHeight  = 900;
constexpr int         kMinWidth      = 390;
constexpr int         kMinHeight     = 640;
constexpr const char* kWindowTitle   = "Sortly - Sorting Lab";
constexpr const char* kWorkspaceName = "Sortly Workspace";

// Dragging or resizing the window blocks the loop on some platforms. Without a cap,
// playback would apply thousands of steps at once when it resumes.
constexpr float kMaxFrameSeconds = 0.1f;

// Frame pacing of the other windows while the main one is minimized.
constexpr double kBackgroundFrameSeconds = 1.0 / 30.0;

} // namespace

GuiApplication::GuiApplication()
    : m_Run([this](SortAlgorithmType type, const RunSettings& settings) {
          // Same seed for every algorithm so they all sort the identical dataset.
          m_Sessions.setSeedProvider(SeedProvider::globalSeed(settings.seed));

          // The range is pinned to the requested count so the builder never clamps it.
          const DataSetConfig config{
              .count    = settings.elementCount,
              .minCount = 1,
              .maxCount = settings.elementCount
          };
          return m_Sessions.createSession(type, config);
      })
{}

int GuiApplication::run()
{
    FOUNDRY_SCOPE_EXIT { vigil::LogSystem::Shutdown(); };

    try
    {
        if (!init())
            return 1;

        FOUNDRY_SCOPE_EXIT { teardown(); };

        while (!Platform::isCloseRequested())
            tickFrame();

        return 0;
    }
    catch (const std::exception& e)
    {
        VIGIL_LOG_ERROR("Unhandled exception: {}", e.what());
        return 1;
    }
}

bool GuiApplication::init()
{
    if (m_Initialized)
        return true;

    static bool s_loggingStarted = false;
    if (!s_loggingStarted)
    {
        vigil::LogSystem::Init({
            .Main         = { .Name = "Sortly" },
            .ConsoleLevel = System::isDebugBuild() ? vigil::LogLevel::Trace
                                                   : vigil::LogLevel::Info
        });
        vigil::CrashHandler::Install();
        ConsoleLog::instance().attach(); // Before the first message, so the console has them all.
        VIGIL_LOG_INFO("Sortly version {}", System::getSortlyVersion().to_string());
        s_loggingStarted = true;
    }

    // Any failure below (return false or exception) releases what was built.
    FOUNDRY_SCOPE_EXIT_NAMED(rollback) { teardown(); };

    try
    {
        if (!Platform::init(kWindowWidth, kWindowHeight, kWindowTitle, kMinWidth, kMinHeight))
            return false;

        ui::loadTextures();
        if (const auto folder = Platform::userThemesDirectory())
            ui::ThemeManager::loadDirectory(*folder);
        m_SystemName = std::format("{} {}", System::getOSName(), System::getArchitecture());

        // Adding a screen section = one new IPanel + one entry here. Sizes are in design pixels.
        using ui::layout::Region;
        m_Workspace.add(std::make_unique<TopBarPanel>(),
                        { .region        = Region::Top,
                          .height        = ui::layout::kMenuRowHeight + ui::layout::kIdentityRowHeight,
                          .compactHeight = ui::layout::kCompactHeaderHeight, });
        // A narrow window shows them as tabs, in this order.
        m_Workspace.add(std::make_unique<VisualizationPanel>(),
                        { .region = Region::Fill, .tab = ICON_CHART "  Visualizer" });
        m_Workspace.add(std::make_unique<ControlsPanel>(),
                        { .region = Region::Left, .width = 260.0f, .tab = ICON_SLIDERS "  Settings" });
        m_Workspace.add(std::make_unique<SummaryPanel>(),
                        { .region = Region::Right, .width = 300.0f, .tab = ICON_TROPHY "  Summary" });

        // Build the default selection up front so the workspace is never empty.
        m_Run.requestStart(m_Settings);

        m_LastFrameTime = std::chrono::steady_clock::now();
        m_Initialized   = true;

        rollback.dismiss();
        return true;
    }
    catch (...)
    {
        VIGIL_LOG_ERROR("Initialization of the GUI application failed");
        return false;
    }
}

void GuiApplication::tickFrame()
{
    if (!m_Initialized)
        return;

    Platform::pollEvents();

    // Moved to a monitor with another resolution/DPI: rebuild fonts and theme before the next frame.
    if (Platform::consumeScaleChange())
        Platform::rescale();

    // A minimized window has a 0x0 framebuffer and may stop waiting for vsync.
    // Sleep until something happens instead of spinning, and pause playback.
    const bool minimized = Platform::isMinimized();
    if (minimized)
    {
        // Windows outside the main one stay on screen, so those keep being drawn, a few times a second.
        if (ImGui::GetPlatformIO().Viewports.Size <= 1)
        {
            Platform::waitEvents();
            m_LastFrameTime = std::chrono::steady_clock::now();
            return;
        }
        Platform::waitEventsFor(kBackgroundFrameSeconds);
    }

    const auto  now       = std::chrono::steady_clock::now();
    const float rawDelta  = std::chrono::duration<float>(now - m_LastFrameTime).count();
    const float deltaTime = std::min(rawDelta, kMaxFrameSeconds);
    m_LastFrameTime       = now;

    executeCommands();
    if (const auto file = Platform::takeThemeFile())
        importThemeFile(*file);
    ui::ThemeManager::update(deltaTime);

    m_Run.setDelayMs(m_Settings.stepDelayMs());
    if (!minimized)
    {
        m_Run.update(deltaTime);
        m_Visuals.update(m_Run.runs(), deltaTime, m_Settings.stepDelayMs(), m_Settings.smoothMotion);
    }

    renderFrame();
}

void GuiApplication::teardown() noexcept
{
    // Newest first. Every step is safe to repeat, so this can run from
    // a failed init(), from the destructor, or after run().
    m_Workspace.clear();
    ui::unloadTextures();
    Platform::shutdown();
    m_Initialized = false;
}

void GuiApplication::renderFrame()
{
    const ImVec4& clear = ui::palette::getColor(ui::palette::Color::Clear);
    Platform::beginFrame(clear.x, clear.y, clear.z, clear.w);
    drawUi();
    Platform::endFrame();
}

void GuiApplication::drawUi()
{
    ui::postShortcuts(m_State);

    if (!Platform::isMinimized())
        drawWorkspace();

    ui::drawNotice(m_State.notice, m_State.noticeSeconds);
    drawConsoleWindow(m_State);
    drawToolWindows(m_Settings, m_State, Platform::canToggleFullscreen(), m_SystemName);
}

void GuiApplication::drawWorkspace()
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

    ImGui::Begin(kWorkspaceName, nullptr, kWorkspaceFlags);
    ImGui::PopStyleVar(2); // Popups and tooltips keep the theme's padding.

    UiContext ctx{ .settings = m_Settings, .run = m_Run, .visuals = m_Visuals, .state = m_State };
    m_Workspace.draw(ctx);

    ImGui::End();
}

void GuiApplication::executeCommands()
{
    for (const Command& command : m_State.queue)
    {
        if (applyRunCommand(command.id, m_Settings, m_Run))
            continue;

        switch (command.id)
        {
            case AppCommand::TogglePreview:  m_State.preview = !m_State.preview; break;
            case AppCommand::ExitPreview:    m_State.preview = false; break;
            case AppCommand::ToggleConsole:  m_State.console.open = !m_State.console.open; break;
            case AppCommand::ToggleSettings: m_State.settingsOpen = !m_State.settingsOpen; break;
            case AppCommand::ToggleShortcuts: m_State.shortcutsOpen = !m_State.shortcutsOpen; break;
            case AppCommand::ToggleAbout:    m_State.aboutOpen = !m_State.aboutOpen; break;
            case AppCommand::NextTheme:      ui::ThemeManager::requestNext(); break;
            case AppCommand::ApplyTheme:     ui::ThemeManager::requestChange(command.arg); break;
            case AppCommand::ImportTheme:    Platform::requestThemeFile(); break;
            case AppCommand::Minimize:       Platform::minimize(); break;
            case AppCommand::ToggleMaximize: Platform::toggleMaximize(); break;
            case AppCommand::Exit:           Platform::requestClose(); break;
            case AppCommand::MinimizeWindow:
                if (const ImGuiViewport* window = ImGui::FindViewportByID(static_cast<ImGuiID>(std::stoul(command.arg))))
                    Platform::minimizeWindow(window->PlatformHandle);
                break;
            case AppCommand::ToggleFullscreen:
                if (Platform::canToggleFullscreen())
                    Platform::toggleFullscreen();
                break;
            default: break; // Run commands, handled above.
        }
    }
    m_State.queue.clear();
}

void GuiApplication::importThemeFile(std::string_view content)
{
    const auto folder = Platform::userThemesDirectory();
    const auto result = ui::ThemeManager::importTheme(content, folder);
    if (!result)
    {
        const std::string_view reason = themeErrorText(result.error());
        VIGIL_LOG_WARN("Theme not imported: {}", reason);
        m_State.showNotice(std::string(reason));
        return;
    }

    ui::ThemeManager::requestChange(result->name);
    const bool lost = folder && !result->saved;
    const std::string message = std::format(R"(Theme "{}" imported{}.)", result->name,
                                            lost ? ", but it could not be saved" : "");
    VIGIL_LOG_INFO("{}", message);
    m_State.showNotice(message);
}

} // namespace Sortly
