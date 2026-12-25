// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Animation/RunVisuals.hpp"
#include "Sortly/RunController.hpp"
#include "Sortly/RunSettings.hpp"
#include "Sortly/SessionManager.hpp"
#include "Sortly/UiState.hpp"

#include <chrono>
#include <memory>
#include <string>
#include <string_view>

namespace Sortly {

class Shell;

class GuiApplication final
{
public:
    GuiApplication();
    ~GuiApplication(); // In the .cpp, where Shell is complete.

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
    void executeCommands();
    void importThemeFile(std::string_view content);

    RunSettings    m_Settings;
    SessionManager m_Sessions;
    RunController  m_Run;
    RunVisuals     m_Visuals;
    UiState        m_State;
    std::string    m_SystemName; // For the About section.

    std::unique_ptr<Shell> m_Shell;

    std::chrono::steady_clock::time_point m_LastFrameTime = std::chrono::steady_clock::now();
    bool                                  m_Initialized   = false;
};

} // namespace Sortly
