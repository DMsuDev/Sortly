// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Gui/Animation/RunVisuals.hpp"
#include "Sortly/Gui/Panels/IPanel.hpp"
#include "Sortly/Gui/RunController.hpp"
#include "Sortly/Gui/RunSettings.hpp"
#include "Sortly/Gui/SessionManager.hpp"

#include <memory>
#include <vector>

namespace Sortly {

class GuiApplication final
{
public:
    GuiApplication();
    ~GuiApplication() = default;

    GuiApplication(const GuiApplication&)            = delete;
    GuiApplication& operator=(const GuiApplication&) = delete;
    GuiApplication(GuiApplication&&)                 = delete;
    GuiApplication& operator=(GuiApplication&&)      = delete;

    /// @brief Initializes subsystems and runs the main application loop.
    /// @return Process exit code (0 on clean exit, 1 on failure).
    [[nodiscard]] int run();

private:
    [[nodiscard]] bool init();
    [[nodiscard]] int  loop();
    void teardown() noexcept;

    void renderFrame();
    void drawUi();
    void handleShortcuts();
    void layoutPanels(UiContext& ctx);

    RunSettings    m_Settings;
    SessionManager m_Sessions;
    RunController  m_Run;
    RunVisuals     m_Visuals;

    std::vector<std::unique_ptr<IPanel>> m_Panels;
};

} // namespace Sortly
