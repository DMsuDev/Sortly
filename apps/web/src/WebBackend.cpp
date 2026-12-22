// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Platform.hpp"
#include "Sortly/System.hpp"
#include "WebImGuiBackend.hpp"
#include "WebWindow.hpp"

#include <foundry/memory/scope_guard.h>

namespace Sortly {

// =============================================================================
// Platform (Window & Render Loop)
// =============================================================================
namespace Platform {

namespace {

WebWindow       s_window;
WebImGuiBackend s_gui;

} // namespace

bool init(int width, int height, const char* title, int /*minWidth*/, int /*minHeight*/)
{
    FOUNDRY_SCOPE_EXIT_NAMED(rollback) { shutdown(); };

    if (!s_window.create(width, height, title))
        return false;

    System::impl::setGlobalScale(s_window.uiScale());

    if (!s_gui.init(s_window.handle()))
        return false;

    rollback.dismiss();
    return true;
}

void shutdown() noexcept   { s_gui.shutdown(); s_window.destroy(); }
void pollEvents() noexcept { s_window.pollEvents(); }
void waitEvents() noexcept {}
void waitEventsFor(double) noexcept {} // The browser paces the frames.

void rescale()
{
    System::impl::setGlobalScale(s_window.uiScale());
    s_gui.rescale();
}

void beginFrame(float r, float g, float b, float a)
{
    s_window.clear(r, g, b, a);
    s_gui.beginFrame();
}

void endFrame()
{
    s_gui.endFrame();
    s_window.swapBuffers();
}

bool isCloseRequested() noexcept    { return false; }
bool isMinimized() noexcept         { return false; }
bool isMaximized() noexcept         { return true; }
bool canToggleFullscreen() noexcept { return false; }
bool isFullscreen() noexcept        { return s_window.isFullscreen(); }
bool hasNativeFrame() noexcept      { return true; }
bool isOnResizeEdge() noexcept      { return false; } // The browser owns the borders.
bool consumeScaleChange() noexcept  { return s_window.consumeScaleChange(); }

void requestClose() noexcept     {}
void minimize() noexcept         {}
void toggleMaximize() noexcept   {}
void toggleFullscreen() noexcept {}
void beginWindowDrag() noexcept  {}
void minimizeWindow(void*) noexcept {} // Windows stay inside the page.

} // namespace Platform

// =============================================================================
// System (OS & Assets)
// =============================================================================
namespace System {

std::string_view getOSName()       { return "Web"; }
std::string      getOSVersion()    { return "WebAssembly"; }
std::string      getArchitecture() { return "wasm32"; }

std::optional<std::filesystem::path> findAsset(std::string_view relative)
{
    if (relative.empty())
        return std::nullopt;

    std::error_code ec;
    const std::filesystem::path path = std::filesystem::path("/assets") / relative;
    if (std::filesystem::exists(path, ec))
        return path;

    return std::nullopt;
}

} // namespace System

} // namespace Sortly
