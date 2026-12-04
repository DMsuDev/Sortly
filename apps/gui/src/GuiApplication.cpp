// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Gui/GuiApplication.hpp"
#include "Sortly/Gui/Platform.hpp"
#include "Sortly/Gui/Scaling.hpp"
#include "Sortly/Gui/System.hpp"
#include "Sortly/Gui/Theme/Palette.hpp"
#include "Sortly/Gui/Theme/ThemeManager.hpp"

#include "Panels/ControlsPanel.hpp"
#include "Panels/SummaryPanel.hpp"
#include "Panels/TopBarPanel.hpp"
#include "Panels/VisualizationPanel.hpp"

#include <imgui.h>

#include <foundry/memory/scope_guard.h>
#include <vigil/crash_guard.h>
#include <vigil/logging/log_system.h>

#include <algorithm>
#include <chrono>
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

// Padding around the workspace: keeps panels clear of the invisible resize border (Window::kResizeBorder).
constexpr float kEdgeInset = 8.0f;

/// @brief Seconds elapsed between consecutive calls to tick(), capped at kMaxFrameSeconds.
class FrameClock
{
public:
    [[nodiscard]] float tick() noexcept
    {
        const auto  now     = std::chrono::steady_clock::now();
        const float elapsed = std::chrono::duration<float>(now - m_Previous).count();
        m_Previous = now;
        return std::min(elapsed, kMaxFrameSeconds);
    }

    /// @brief Forgets the time spent paused, so the next tick() starts from zero.
    void reset() noexcept { m_Previous = std::chrono::steady_clock::now(); }

private:
    std::chrono::steady_clock::time_point m_Previous = std::chrono::steady_clock::now();
};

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
    vigil::LogSystem::Init({
        .Main         = { .Name = "Sortly" },
        .ConsoleLevel = System::isDebugBuild() ? vigil::LogLevel::Trace
                                               : vigil::LogLevel::Info
    });
    FOUNDRY_SCOPE_EXIT { vigil::LogSystem::Shutdown(); };

    vigil::CrashHandler::Install();

    VIGIL_LOG_INFO("Sortly version {}", System::getSortlyVersion().to_string());

    try
    {
        if (!init())
            return 1;

        FOUNDRY_SCOPE_EXIT { teardown(); };
        return loop();
    }
    catch (const std::exception& e)
    {
        VIGIL_LOG_ERROR("Unhandled exception: {}", e.what());
        return 1;
    }
}

bool GuiApplication::init()
{
    // Any failure below (return false or exception) releases what was built.
    FOUNDRY_SCOPE_EXIT_NAMED(rollback) { teardown(); };

    try
    {
        if (!Platform::init(kWindowWidth, kWindowHeight, kWindowTitle, kMinWidth, kMinHeight))
            return false;

        // Adding a screen section = one new IPanel (with its dock) + one line here.
        m_Panels.push_back(std::make_unique<TopBarPanel>());
        m_Panels.push_back(std::make_unique<ControlsPanel>());
        m_Panels.push_back(std::make_unique<VisualizationPanel>());
        m_Panels.push_back(std::make_unique<SummaryPanel>());

        // Build the default selection up front so the workspace is never empty.
        m_Run.requestStart(m_Settings);

        rollback.dismiss();
        return true;
    }
    catch (...)
    {
        VIGIL_LOG_ERROR("Initialization of the GUI application failed");
        return false;
    }
}

int GuiApplication::loop()
{
    FrameClock clock;

    while (!Platform::isCloseRequested())
    {
        Platform::pollEvents();

        // Moved to a monitor with another resolution/DPI: rebuild fonts and theme before the next frame.
        if (Platform::consumeScaleChange())
            Platform::rescale();

        // A minimized window has a 0x0 framebuffer and may stop waiting for vsync.
        // Sleep until something happens instead of spinning, and pause playback.
        if (Platform::isMinimized())
        {
            Platform::waitEvents();
            clock.reset();
            continue;
        }

        const float deltaTime = clock.tick();

        ui::ThemeManager::update();

        m_Run.setDelayMs(m_Settings.stepDelayMs());
        m_Run.update(deltaTime);
        m_Visuals.update(m_Run.runs(), deltaTime, m_Settings.stepDelayMs(), m_Settings.smoothMotion);

        renderFrame();
    }

    return 0;
}

void GuiApplication::teardown() noexcept
{
    // Newest first. Every step is safe to repeat, so this can run from
    // a failed init() and again after loop().
    m_Panels.clear();
    Platform::shutdown();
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

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ui::scaled(kEdgeInset, kEdgeInset));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

    constexpr ImGuiWindowFlags kWorkspaceFlags =
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBringToFrontOnFocus;

    ImGui::Begin(kWorkspaceName, nullptr, kWorkspaceFlags);

    handleShortcuts();

    UiContext ctx{ .settings = m_Settings, .run = m_Run, .visuals = m_Visuals };
    layoutPanels(ctx);

    ImGui::End();
    ImGui::PopStyleVar(2);
}

void GuiApplication::handleShortcuts()
{
    if (ImGui::IsKeyPressed(ImGuiKey_F11, false))
        Platform::toggleFullscreen();

    if (ImGui::GetIO().WantTextInput)
        return;

    const bool hasMatchingRuns = !m_Run.runs().empty() && m_Settings.complete() && m_Run.matches(m_Settings);

    if (ImGui::IsKeyPressed(ImGuiKey_Space, false))
    {
        if (m_Run.anyPlaying())
            m_Run.pauseAll();
        else if (hasMatchingRuns)
            m_Run.playAll();
    }
    else if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true) && hasMatchingRuns)
    {
        m_Run.stepAll(false);
    }
    else if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true) && hasMatchingRuns)
    {
        m_Run.stepAll(true);
    }
    else if (ImGui::IsKeyPressed(ImGuiKey_R, false) && m_Settings.complete())
    {
        m_Run.requestStart(m_Settings);
    }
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
