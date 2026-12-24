// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/ImGuiBackend.hpp"
#include "Sortly/Platform.hpp"
#include "Sortly/System.hpp"
#include "AppIcon.hpp"
#include "ThemeFiles.hpp"
#include "Window.hpp"

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <foundry/memory/scope_guard.h>
#include <foundry/platform/paths.h>
#include <vigil/logging/log_system.h>

#include <cerrno>
#include <cstring>
#include <format>
#include <utility>

#if defined(OS_WINDOWS)
    #include <Windows.h>
    extern "C" LONG WINAPI RtlGetVersion(OSVERSIONINFOW* version);
#elif defined(OS_LINUX) || defined(OS_MACOS)
    #include <sys/utsname.h>
#endif

namespace Sortly {

// =============================================================================
// Platform (Window & Render Loop)
// =============================================================================
namespace Platform {

namespace {

Window       s_window;
ImGuiBackend s_gui;

std::optional<std::string> s_themeFile;

void updateEdgeCursor(Window::Edges edges) noexcept
{
    if (edges == Window::kEdgeNone)
        return;

    const bool horizontal = (edges & (Window::kEdgeLeft | Window::kEdgeRight)) != 0;
    const bool vertical   = (edges & (Window::kEdgeTop | Window::kEdgeBottom)) != 0;
    const bool nwse       = ((edges & Window::kEdgeLeft) != 0) == ((edges & Window::kEdgeTop) != 0);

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

bool init(int width, int height, const char* title, int minWidth, int minHeight)
{
    FOUNDRY_SCOPE_EXIT_NAMED(rollback) { shutdown(); };

    if (!s_window.create(width, height, title, minWidth, minHeight))
        return false;

    System::impl::setGlobalScale(s_window.uiScale());

    const ImGuiBackendOptions gui{
        .glslVersion     = "#version 330",
        // Wayland lets no app place its windows, so there they stay inside the main one.
        .windowsCanLeave = glfwGetPlatform() != GLFW_PLATFORM_WAYLAND,
        .systemFrames    = s_window.hasOsFrame(),
        .onWindowCreated = setAppIcon,
    };
    if (!s_gui.init(s_window.handle(), gui))
        return false;

    rollback.dismiss();
    return true;
}

void shutdown() noexcept          { s_gui.shutdown(); s_window.destroy(); }
void pollEvents() noexcept        { s_window.pollEvents(); }
void waitEvents() noexcept        { s_window.waitEvents(); }
void waitEventsFor(double seconds) noexcept { glfwWaitEventsTimeout(seconds); }
void rescale()                    { System::impl::setGlobalScale(s_window.uiScale()); s_gui.rescale(); }

void beginFrame(float r, float g, float b, float a)
{
    s_window.clear(r, g, b, a);
    s_gui.beginFrame();
    updateEdgeCursor(s_window.activeEdges());
}

void endFrame()
{
    s_gui.endFrame();
    s_window.swapBuffers();
}

bool isCloseRequested() noexcept    { return s_window.isCloseRequested(); }
bool isMinimized() noexcept         { return s_window.isMinimized(); }
bool isMaximized() noexcept         { return s_window.isMaximized(); }
bool isFullscreen() noexcept        { return s_window.isFullscreen(); }
bool canToggleFullscreen() noexcept { return true; }
bool hasNativeFrame() noexcept      { return s_window.hasOsFrame(); }
bool isOnResizeEdge() noexcept      { return s_window.activeEdges() != Window::kEdgeNone; }
bool consumeScaleChange() noexcept  { return s_window.consumeScaleChange(); }

void requestClose() noexcept       { s_window.requestClose(); }
void minimize() noexcept           { s_window.minimize(); }
void toggleMaximize() noexcept     { s_window.toggleMaximize(); }
void toggleFullscreen() noexcept   { s_window.toggleFullscreen(); }
void beginWindowDrag() noexcept    { s_window.beginDrag(); }

void minimizeWindow(void* handle) noexcept
{
    if (handle)
        glfwIconifyWindow(static_cast<GLFWwindow*>(handle));
}

// The dialog is modal, so the render loop waits for it.
void requestThemeFile()
{
    if (const auto path = pickThemePath(s_window.handle()))
        s_themeFile = readThemeFile(*path);
}

std::optional<std::string> takeThemeFile() { return std::exchange(s_themeFile, std::nullopt); }

std::optional<std::filesystem::path> userThemesDirectory() { return userThemesFolder(); }

} // namespace Platform

// =============================================================================
// System (OS & Assets)
// =============================================================================
namespace System {

std::string_view getOSName()
{
    #if defined(OS_WINDOWS)
        return "Windows";
    #elif defined(OS_MACOS)
        return "macOS";
    #elif defined(OS_LINUX)
        return "Linux";
    #else
        return "Unknown";
    #endif
}

std::string getOSVersion()
{
    #if defined(OS_WINDOWS)
        OSVERSIONINFOW info{};
        info.dwOSVersionInfoSize = sizeof(info);
        if (const LONG status = RtlGetVersion(&info); status != 0)
        {
            VIGIL_LOG_WARN("Could not query Windows version (NTSTATUS: {})", status);
            return "Unknown";
        }
        return std::format("{}.{}.{}", info.dwMajorVersion, info.dwMinorVersion, info.dwBuildNumber);

    #elif defined(OS_LINUX) || defined(OS_MACOS)
        struct utsname details{};
        if (uname(&details) != 0)
        {
            VIGIL_LOG_WARN("Could not query OS version: {}", std::strerror(errno));
            return "Unknown";
        }
        return std::format("{} {}", details.release, details.version);
    #else
        return "Unknown";
    #endif
}

std::string_view getArchitecture()
{
    #if defined(OS_WINDOWS)
        SYSTEM_INFO info{};
        ::GetNativeSystemInfo(&info);

        switch (info.wProcessorArchitecture)
        {
            case PROCESSOR_ARCHITECTURE_AMD64: return "x86_64";
            case PROCESSOR_ARCHITECTURE_ARM:   return "ARM";
            case PROCESSOR_ARCHITECTURE_ARM64: return "ARM64";
            case PROCESSOR_ARCHITECTURE_IA64:  return "IA64";
            case PROCESSOR_ARCHITECTURE_INTEL: return "x86";
            default:                           return "Unknown";
        }
    #elif defined(OS_LINUX) || defined(OS_MACOS)
        // Static so the returned view stays valid.
        static const utsname details = [] {
            utsname out{};
            if (uname(&out) != 0)
                out.machine[0] = '\0';
            return out;
        }();
        return details.machine[0] != '\0' ? std::string_view(details.machine) : std::string_view("Unknown");
    #else
        return "Unknown";
    #endif
}

std::optional<std::filesystem::path> findAsset(std::string_view relative)
{
    if (relative.empty())
        return std::nullopt;

    namespace fs = std::filesystem;

    std::error_code ec;
    const fs::path assets = fs::path("assets") / relative;
    const fs::path candidates[] = {
        foundry::platform::executable_directory(ec) / assets,
        assets,
    };

    for (const fs::path& candidate : candidates)
        if (fs::exists(candidate, ec))
            return candidate;

    return std::nullopt;
}

} // namespace System

} // namespace Sortly
