// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Gui/GuiApplication.hpp"
#include "Sortly/Gui/Theme/Palette.hpp"
#include "Sortly/Gui/Theme/ThemeManager.hpp"
#include "Sortly/Gui/Scaling.hpp"
#include "Sortly/Gui/System.hpp"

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
#include <utility>
#include <chrono>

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
    [[nodiscard]] float tick()
    {
        const auto  now     = std::chrono::steady_clock::now();
        const float elapsed = std::chrono::duration<float>(now - m_Previous).count();
        m_Previous = now;
        return std::min(elapsed, kMaxFrameSeconds);
    }

    /// @brief Forgets the time spent paused, so the next tick() starts from zero.
    void reset() { m_Previous = std::chrono::steady_clock::now(); }

private:
    std::chrono::steady_clock::time_point m_Previous = std::chrono::steady_clock::now();
};

// The window has no OS frame, so the resize cursor has to be set by hand.
void applyEdgeCursor(Window::Edges edges)
{
    if (edges == Window::kEdgeNone)
        return;

    const bool horizontal = (edges & (Window::kEdgeLeft | Window::kEdgeRight)) != 0;
    const bool vertical   = (edges & (Window::kEdgeTop | Window::kEdgeBottom)) != 0;
    // Top-left and bottom-right share a diagonal; the other two corners share the other one.
    const bool nwse = ((edges & Window::kEdgeLeft) != 0) == ((edges & Window::kEdgeTop) != 0);

    ImGuiMouseCursor cursor = ImGuiMouseCursor_Arrow;
    if (horizontal && vertical)
        cursor = nwse ? ImGuiMouseCursor_ResizeNWSE : ImGuiMouseCursor_ResizeNESW;
    else if (horizontal)
        cursor = ImGuiMouseCursor_ResizeEW;
    else
        cursor = ImGuiMouseCursor_ResizeNS;

    ImGui::SetMouseCursor(cursor);
}

} // namespace

GuiApplication::GuiApplication()
    : m_Config { .name = "Sortly", .verboseLogging = true }
    , m_Run([this](SortAlgorithmType type, const RunSettings& settings) {
          // Same seed for every algorithm, so they all sort the same dataset.
          m_Sessions.setSeedProvider(SeedProvider::globalSeed(settings.seed));
          // The range is pinned to the requested count so the builder never clamps it.
          return m_Sessions.createSession(
              type, DataSetConfig{ .count = settings.elementCount, .minCount = 1, .maxCount = settings.elementCount });
      })
{}

int GuiApplication::Run()
{
    vigil::LogSystem::Init({
        .Name         = m_Config.name,
        .LogDir       = m_Config.logDir,
        .LogFile      = m_Config.logFile,
        .ConsoleLevel = m_Config.verboseLogging ? vigil::LogLevel::Trace
                                                : vigil::LogLevel::Info
    });

    vigil::CrashHandler::Install();

    VIGIL_LOG_INFO("{} version {}", m_Config.name, System::getSortlyVersion().to_string());

    try
    {
        if (!init())
            return 1;

        FOUNDRY_SCOPE_EXIT {teardown(); };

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
        // The UI layer needs the window's GL context current, so the order is fixed.
        if (!m_Window.create(kWindowWidth, kWindowHeight, kWindowTitle, kMinWidth, kMinHeight))
            return false;

        System::impl::setGlobalScale(m_Window.uiScale());

        if (!m_Gui.init(m_Window.handle()))
            return false;

        // Adding a screen section = one new IPanel (with its dock) + one line here.
        m_Panels.push_back(std::make_unique<TopBarPanel>(m_Window));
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

    while (!m_Window.isCloseRequested())
    {
        m_Window.pollEvents();

        // Moved to a monitor with another resolution/DPI: rebuild fonts and theme before the next frame.
        if (m_Window.consumeScaleChange())
        {
            System::impl::setGlobalScale(m_Window.uiScale());
            m_Gui.rescale();
        }

        // A minimized window has a 0x0 framebuffer and may stop waiting for vsync.
        // Sleep until something happens instead of spinning, and pause playback.
        if (m_Window.isMinimized())
        {
            m_Window.waitEvents();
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
    m_Gui.shutdown();
    m_Window.destroy();
}

void GuiApplication::renderFrame()
{
    const ImVec4& clear = ui::palette::getColor(ui::palette::Color::Clear);
    m_Window.clear(clear.x, clear.y, clear.z, clear.w);

    m_Gui.beginFrame();
    drawUi();
    m_Gui.endFrame();

    m_Window.swapBuffers();
}

void GuiApplication::drawUi()
{
    const auto& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ui::scaled(kEdgeInset, kEdgeInset));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::Begin(kWorkspaceName, nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);

    applyEdgeCursor(m_Window.activeEdges());
    if (ImGui::IsKeyPressed(ImGuiKey_F11, false))
        m_Window.toggleFullscreen();

    UiContext ctx{ .settings = m_Settings, .run = m_Run, .visuals = m_Visuals };
    layoutPanels(ctx);

    ImGui::End();
    ImGui::PopStyleVar(2);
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

        ctx.width = panel->dock() == PanelDock::Fill ? -reservedRight : panel->width();

        if (rowStarted)
            ImGui::SameLine(0.0f, gap);

        panel->draw(ctx);
        rowStarted = true;
    }
}

} // namespace Sortly
