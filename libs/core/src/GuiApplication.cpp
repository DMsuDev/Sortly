// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/GuiApplication.hpp"
#include "Sortly/Platform.hpp"
#include "Sortly/Scaling.hpp"
#include "Sortly/System.hpp"
#include "Sortly/Theme/Palette.hpp"
#include "Sortly/Theme/ThemeManager.hpp"
#include "Sortly/Theme/UiTextures.hpp"

#include "Panels/ControlsPanel.hpp"
#include "Panels/SummaryPanel.hpp"
#include "Panels/TopBarPanel.hpp"
#include "Panels/VisualizationPanel.hpp"

#include <imgui.h>

#include <foundry/memory/scope_guard.h>
#include <vigil/crash_guard.h>
#include <vigil/logging/log_system.h>

#include <algorithm>
#include <exception>

namespace Sortly {

namespace {

constexpr int         kWindowWidth   = 1440;
constexpr int         kWindowHeight  = 900;
constexpr int         kMinWidth      = 1180;
constexpr int         kMinHeight     = 720;
constexpr const char* kWindowTitle   = "Sortly - Sorting Lab";
constexpr const char* kWorkspaceName = "Sortly Workspace";

// Dragging or resizing the window blocks the loop on some platforms. Without a cap,
// playback would apply thousands of steps at once when it resumes.
constexpr float kMaxFrameSeconds = 0.1f;

// Gap between panels, in device-independent pixels.
constexpr float kPanelGap = 14.0f;

// Extra edge padding used only when Sortly draws its own custom borderless window frame,
// keeping the UI clear of the invisible resize grab area.
constexpr float kEdgeInset = 8.0f;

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

        // Adding a screen section = one new IPanel (with its dock) + one line here.
        m_Panels.push_back(std::make_unique<TopBarPanel>());
        m_Panels.push_back(std::make_unique<ControlsPanel>());
        m_Panels.push_back(std::make_unique<VisualizationPanel>());
        m_Panels.push_back(std::make_unique<SummaryPanel>());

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
    if (Platform::isMinimized())
    {
        Platform::waitEvents();
        m_LastFrameTime = std::chrono::steady_clock::now();
        return;
    }

    const auto  now       = std::chrono::steady_clock::now();
    const float rawDelta  = std::chrono::duration<float>(now - m_LastFrameTime).count();
    const float deltaTime = std::min(rawDelta, kMaxFrameSeconds);
    m_LastFrameTime       = now;

    executeCommands();
    ui::ThemeManager::update(deltaTime);

    m_Run.setDelayMs(m_Settings.stepDelayMs());
    m_Run.update(deltaTime);
    m_Visuals.update(m_Run.runs(), deltaTime, m_Settings.stepDelayMs(), m_Settings.smoothMotion);

    renderFrame();
}

void GuiApplication::teardown() noexcept
{
    // Newest first. Every step is safe to repeat, so this can run from
    // a failed init(), from the destructor, or after run().
    m_Panels.clear();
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
    const auto& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);

    // Only reserve resize-border padding when the window is in custom borderless windowed mode.
    const bool  needsResizeInset = !Platform::hasNativeFrame() && !Platform::isMaximized() && !Platform::isFullscreen();
    const float inset            = needsResizeInset ? ui::scaled(kEdgeInset) : 0.0f;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(inset, inset));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

    constexpr ImGuiWindowFlags kWorkspaceFlags =
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBringToFrontOnFocus;

    ImGui::Begin(kWorkspaceName, nullptr, kWorkspaceFlags);

    handleShortcuts();

    UiContext ctx{ .settings = m_Settings, .run = m_Run, .visuals = m_Visuals, .state = m_State };
    layoutPanels(ctx);

    ImGui::End();
    ImGui::PopStyleVar(2);
}

void GuiApplication::handleShortcuts()
{
    if (ImGui::IsKeyPressed(ImGuiKey_F11, false))
        m_State.post(AppCommand::ToggleFullscreen);

    if (ImGui::GetIO().WantTextInput)
        return;

    if (ImGui::IsKeyPressed(ImGuiKey_Space, false))
        m_State.post(AppCommand::TogglePlay);
    else if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true))
        m_State.post(AppCommand::StepBack);
    else if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true))
        m_State.post(AppCommand::StepForward);
    else if (ImGui::IsKeyPressed(ImGuiKey_R, false))
        m_State.post(AppCommand::ResetAll);
}

void GuiApplication::executeCommands()
{
    for (const Command& command : m_State.queue)
    {
        if (applyRunCommand(command.id, m_Settings, m_Run))
            continue;

        switch (command.id)
        {
            case AppCommand::NextTheme:      ui::ThemeManager::requestNext(); break;
            case AppCommand::ApplyTheme:     ui::ThemeManager::requestChange(command.arg); break;
            case AppCommand::Minimize:       Platform::minimize(); break;
            case AppCommand::ToggleMaximize: Platform::toggleMaximize(); break;
            case AppCommand::Exit:           Platform::requestClose(); break;
            case AppCommand::ToggleFullscreen:
                if (Platform::canToggleFullscreen())
                    Platform::toggleFullscreen();
                break;
            default: break; // Run commands, handled above.
        }
    }
    m_State.queue.clear();
}

void GuiApplication::layoutPanels(UiContext& ctx)
{
    // Top panels take a full-width row. Other panels sit side by side on the
    // row below. Fill panels take whatever the fixed-width Right panels leave over.
    const float gap = ui::scaled(kPanelGap);

    float reservedRight = 0.0f;
    for (const auto& panel : m_Panels)
        if (panel->dock() == PanelDock::Right)
            reservedRight += gap + panel->width();

    bool rowStarted = false;

    for (auto& panel : m_Panels)
    {
        if (panel->dock() == PanelDock::Top)
        {
            ctx.width = 0.0f;
            panel->draw(ctx);
            rowStarted = false;
            continue;
        }

        ctx.width = (panel->dock() == PanelDock::Fill) ? -reservedRight : panel->width();

        if (rowStarted)
            ImGui::SameLine(0.0f, gap);

        panel->draw(ctx);
        rowStarted = true;
    }
}

} // namespace Sortly
