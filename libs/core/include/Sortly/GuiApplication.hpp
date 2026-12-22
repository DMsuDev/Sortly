// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Animation/RunVisuals.hpp"
#include "Sortly/Panels/IPanel.hpp"
#include "Sortly/RunController.hpp"
#include "Sortly/RunSettings.hpp"
#include "Sortly/SessionManager.hpp"
#include "Sortly/UiState.hpp"

#include <chrono>
#include <memory>
#include <vector>

namespace Sortly {

class GuiApplication final
{
public:
    GuiApplication();
    ~GuiApplication() { teardown(); }

    GuiApplication(const GuiApplication&)            = delete;
    GuiApplication& operator=(const GuiApplication&) = delete;
    GuiApplication(GuiApplication&&)                 = delete;
    GuiApplication& operator=(GuiApplication&&)      = delete;

    /// @brief Blocking runner for desktop platforms (init -> loop -> teardown).
    /// @return Process exit code (0 on clean exit, 1 on failure).
    [[nodiscard]] int run();

    // Granular lifecycle for event-driven platforms (e.g. WebAssembly / Emscripten).
    [[nodiscard]] bool init();

    void tickFrame();
    void teardown() noexcept;

private:
    void renderFrame();
    void drawUi();
    void handleShortcuts();
    void executeCommands();
    void layoutPanels(UiContext& ctx);

    RunSettings    m_Settings;
    SessionManager m_Sessions;
    RunController  m_Run;
    RunVisuals     m_Visuals;
    UiState        m_State;

    std::vector<std::unique_ptr<IPanel>> m_Panels;

    std::chrono::steady_clock::time_point m_LastFrameTime = std::chrono::steady_clock::now();
    bool                                  m_Initialized   = false;
};

} // namespace Sortly
