// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Gui/Window.hpp"
#include "Sortly/Gui/ImGuiLayer.hpp"
#include "Sortly/Gui/Panels/IPanel.hpp"
#include "Sortly/Gui/RunController.hpp"
#include "Sortly/Gui/RunSettings.hpp"
#include "Sortly/Gui/SessionManager.hpp"

#include "Sortly/Gui/Animation/RunVisuals.hpp"

#include <memory>
#include <string>
#include <vector>

namespace Sortly {

struct ApplicationConfig
{
    std::string name = "Sortly";
    bool verboseLogging = false;

    // When GUI build has no console, logs can be stored in files instead.
    std::string logDir = "logs";
    std::string logFile = "sortly.log";
};

class GuiApplication final
{
public:
    GuiApplication();

    ~GuiApplication() = default;
    GuiApplication(const GuiApplication&) = delete;
    GuiApplication& operator=(const GuiApplication&) = delete;
    GuiApplication(GuiApplication&&) = delete;
    GuiApplication& operator=(GuiApplication&&) = delete;

    /// @return Process exit code.
    [[nodiscard]] int Run();

private:
    [[nodiscard]] bool init();
    [[nodiscard]] int loop();

    void teardown() noexcept;
    void renderFrame();
    void drawUi();
    void layoutPanels(UiContext& ctx);

    ApplicationConfig m_Config;

    // Members are destroyed in reverse order: panels, then the UI layer, then the window.
    Window         m_Window;
    ImGuiLayer     m_Gui;
    RunSettings    m_Settings;
    SessionManager m_Sessions;
    RunController  m_Run;
    RunVisuals     m_Visuals;
    std::vector<std::unique_ptr<IPanel>> m_Panels;
};

} // namespace Sortly
