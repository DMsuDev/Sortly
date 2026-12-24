// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/ImGuiBackend.hpp"
#include "Sortly/Theme/FontManager.hpp"
#include "Sortly/Theme/ThemeManager.hpp"
#include "Sortly/Theme/UiTheme.hpp"

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <implot.h>

#include <vigil/assert.h>
#include <vigil/logging/log_system.h>
#include <foundry/memory/scope_guard.h>

namespace Sortly {

namespace {

// ImGui calls a plain function pointer, so the callback cannot live in the object.
void (*s_createBackendWindow)(ImGuiViewport*) = nullptr;
void (*s_onWindowCreated)(GLFWwindow*)        = nullptr;

void createBackendWindowAndReport(ImGuiViewport* viewport)
{
    s_createBackendWindow(viewport);
    s_onWindowCreated(static_cast<GLFWwindow*>(viewport->PlatformHandle));
}

} // namespace

bool ImGuiBackend::init(GLFWwindow* window, const ImGuiBackendOptions& options)
{
    shutdown();
    FOUNDRY_SCOPE_EXIT_NAMED(shutdownGuard) { shutdown(); };

    // Font and theme loading may throw; init() reports failure instead.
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

        if (!ImGui_ImplOpenGL3_Init(options.glslVersion))
        {
            VIGIL_LOG_ERROR("ImGui OpenGL3 backend initialization failed");
            return false;
        }
        m_Stage = Stage::OpenGlBackend;

        ui::applyTheme();

        ImGuiIO &io = ImGui::GetIO();
        io.IniFilename = nullptr; // Disable saving .ini file

        if (options.windowsCanLeave)
            io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
        io.ConfigViewportsNoDecoration = !options.systemFrames; // Menus and tooltips never get one.

        s_onWindowCreated = options.onWindowCreated;
        if (s_onWindowCreated != nullptr)
        {
            ImGuiPlatformIO& platform      = ImGui::GetPlatformIO();
            s_createBackendWindow          = platform.Platform_CreateWindow;
            platform.Platform_CreateWindow = createBackendWindowAndReport;
        }

        shutdownGuard.dismiss();
        return true;
    }
    catch (...)
    {
        VIGIL_LOG_ERROR("ImGui backend initialization threw an exception");
        return false;
    }
}

void ImGuiBackend::shutdown() noexcept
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

void ImGuiBackend::rescale()
{
    if (!isReady())
        return;

    try
    {
        // Drops the backend's font texture; the next beginFrame() recreates it from the new atlas.
        ImGui_ImplOpenGL3_DestroyDeviceObjects();
        ui::FontManager::load();
        ui::ThemeManager::reapplyCurrentTheme();
    }
    catch (...)
    {
        VIGIL_LOG_ERROR("UI rescale failed");
    }
}

void ImGuiBackend::beginFrame()
{
    VIGIL_ASSERT_MSG(m_Stage == Stage::OpenGlBackend, "ImGuiBackend::beginFrame called before initialization");

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void ImGuiBackend::endFrame()
{
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    if ((ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) == 0)
        return;

    // Windows outside the main one draw with their own GL context; the main one must be current again.
    GLFWwindow* context = glfwGetCurrentContext();
    ImGui::UpdatePlatformWindows();
    ImGui::RenderPlatformWindowsDefault();
    glfwMakeContextCurrent(context);
}

} // namespace Sortly
