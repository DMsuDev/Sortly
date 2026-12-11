// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "WebImGuiBackend.hpp"
#include "Sortly/Theme/FontManager.hpp"
#include "Sortly/Theme/ThemeManager.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <implot.h>

#include <foundry/memory/scope_guard.h>
#include <vigil/assert.h>
#include <vigil/logging/log_system.h>

namespace Sortly {

namespace {

constexpr const char* kGlslVersion = "#version 300 es";

} // namespace

bool WebImGuiBackend::init(GLFWwindow* window)
{
    shutdown();
    FOUNDRY_SCOPE_EXIT_NAMED(shutdownGuard) { shutdown(); };

    try
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        m_Stage = Stage::ImGui;

        ImPlot::CreateContext();
        m_Stage = Stage::ImPlot;

        ui::registerDefaultFonts();
        if (!ui::FontManager::load())
            VIGIL_LOG_WARN("No fonts could be baked");

        if (!ImGui_ImplGlfw_InitForOpenGL(window, true))
        {
            VIGIL_LOG_ERROR("ImGui GLFW backend initialization failed");
            return false;
        }
        m_Stage = Stage::GlfwBackend;

        if (!ImGui_ImplOpenGL3_Init(kGlslVersion))
        {
            VIGIL_LOG_ERROR("ImGui OpenGL ES3 backend initialization failed");
            return false;
        }
        m_Stage = Stage::OpenGlBackend;

        ui::applyTheme();
        ImGui::GetIO().IniFilename = nullptr;

        shutdownGuard.dismiss();
        return true;
    }
    catch (...)
    {
        VIGIL_LOG_ERROR("WebImGuiBackend initialization threw an exception");
        return false;
    }
}

void WebImGuiBackend::shutdown() noexcept
{
    switch (m_Stage)
    {
        case Stage::OpenGlBackend: ImGui_ImplOpenGL3_Shutdown(); [[fallthrough]];
        case Stage::GlfwBackend:   ImGui_ImplGlfw_Shutdown();    [[fallthrough]];
        case Stage::ImPlot:        ImPlot::DestroyContext();     [[fallthrough]];

        case Stage::ImGui:
            ImGui::DestroyContext();
            ui::FontManager::clear();
            ui::ThemeManager::clearHandlers();
            [[fallthrough]];

        case Stage::None:
            break;
    }
    m_Stage = Stage::None;
}

void WebImGuiBackend::rescale()
{
    if (!isReady())
        return;

    try
    {
        ImGui_ImplOpenGL3_DestroyDeviceObjects();
        ui::FontManager::load();
        ui::ThemeManager::reapplyCurrentTheme();
    }
    catch (...)
    {
        VIGIL_LOG_ERROR("Web UI rescale failed");
    }
}

void WebImGuiBackend::beginFrame()
{
    VIGIL_ASSERT_MSG(m_Stage == Stage::OpenGlBackend, "WebImGuiBackend::beginFrame called before initialization");

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void WebImGuiBackend::endFrame()
{
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

} // namespace Sortly
