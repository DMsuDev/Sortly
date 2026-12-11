// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "WebWindow.hpp"
#include "Sortly/System.hpp"

#include <GLFW/glfw3.h>
#include <GLES3/gl3.h>
#include <emscripten/html5.h>

#include <foundry/memory/scope_guard.h>
#include <foundry/types/semantic_version.h>
#include <vigil/logging/log_system.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace Sortly {

namespace {

constexpr float kScaleEpsilon = 0.01f;

struct Size
{
    int width  = 0;
    int height = 0;
};

[[nodiscard]] Size framebufferSizeOf(GLFWwindow* window) noexcept
{
    Size fb;
    if (window)
        glfwGetFramebufferSize(window, &fb.width, &fb.height);
    return fb;
}

EM_BOOL onBrowserResize(int /*eventType*/, const EmscriptenUiEvent* /*uiEvent*/, void* userData)
{
    if (auto* window = static_cast<WebWindow*>(userData))
        window->syncCanvasSize();
    return EM_TRUE;
}

EM_BOOL onFullscreenChange(int /*eventType*/, const EmscriptenFullscreenChangeEvent* event, void* userData)
{
    const bool active = event->isFullscreen == EM_TRUE;
    VIGIL_LOG_DEBUG("Browser fullscreen {}", active ? "entered" : "exited");

    if (auto* window = static_cast<WebWindow*>(userData))
    {
        window->setFullscreenState(active);
        window->syncCanvasSize();
    }
    return EM_TRUE;
}

void queryWebGLContext()
{
    const auto* vendor   = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
    const auto* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));

    if (vendor)
        System::impl::setGPUVendor(vendor);
    if (renderer)
        System::impl::setGLRenderer(renderer);

    GLint major = 0;
    GLint minor = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &major);
    glGetIntegerv(GL_MINOR_VERSION, &minor);

    if (major > 0)
    {
        System::impl::setGLVersion(foundry::types::SemanticVersion(
            static_cast<std::uint32_t>(major),
            static_cast<std::uint32_t>(minor),
            0));
    }
}

} // namespace

void WebWindow::Deleter::operator()(GLFWwindow* window) const noexcept
{
    glfwDestroyWindow(window);
}

bool WebWindow::create(int width, int height, const char* title)
{
    destroy();
    FOUNDRY_SCOPE_EXIT_NAMED(destroyGuard) { destroy(); };

    if (!glfwInit())
    {
        VIGIL_LOG_ERROR("GLFW initialization failed on Web");
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);

    m_Handle.reset(glfwCreateWindow(width, height, title, nullptr, nullptr));
    if (!m_Handle)
    {
        VIGIL_LOG_ERROR("WebGL2 window creation failed");
        return false;
    }

    glfwMakeContextCurrent(m_Handle.get());
    queryWebGLContext();

    m_UiScale = std::max(1.0f, static_cast<float>(emscripten_get_device_pixel_ratio()));
    syncCanvasSize();

    const Size fb = framebufferSizeOf(m_Handle.get());
    VIGIL_LOG_DEBUG("Web canvas created: framebuffer {}x{} (dpr: {:.2f})",
                    fb.width, fb.height, m_UiScale);

    emscripten_set_resize_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, this, EM_FALSE, onBrowserResize);
    emscripten_set_fullscreenchange_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, this, EM_FALSE, onFullscreenChange);

    destroyGuard.dismiss();
    return true;
}

void WebWindow::destroy() noexcept
{
    emscripten_set_resize_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, EM_FALSE, nullptr);
    emscripten_set_fullscreenchange_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, nullptr, EM_FALSE, nullptr);

    if (m_Handle && glfwGetCurrentContext() == m_Handle.get())
        glfwMakeContextCurrent(nullptr);

    m_Handle.reset();
    glfwTerminate();

    m_UiScale      = 1.0f;
    m_ScaleChanged = false;
    m_Fullscreen   = false;
}

void WebWindow::pollEvents() noexcept
{
    if (m_Handle)
        glfwPollEvents();
}

void WebWindow::syncCanvasSize() noexcept
{
    if (!m_Handle)
        return;

    double cssWidth  = 0.0;
    double cssHeight = 0.0;
    emscripten_get_element_css_size("html", &cssWidth, &cssHeight);

    const float dpr = std::max(1.0f, static_cast<float>(emscripten_get_device_pixel_ratio()));
    if (std::abs(dpr - m_UiScale) > kScaleEpsilon)
    {
        VIGIL_LOG_DEBUG("Web UI scale {:.2f} -> {:.2f}", m_UiScale, dpr);
        m_UiScale      = dpr;
        m_ScaleChanged = true;
    }

    const int fbWidth  = std::max(1, static_cast<int>(std::lround(cssWidth * static_cast<double>(dpr))));
    const int fbHeight = std::max(1, static_cast<int>(std::lround(cssHeight * static_cast<double>(dpr))));

    const Size current = framebufferSizeOf(m_Handle.get());
    if (current.width == fbWidth && current.height == fbHeight)
        return;

    glfwSetWindowSize(m_Handle.get(), fbWidth, fbHeight);
    VIGIL_LOG_TRACE("Web canvas resized: CSS {:.0f}x{:.0f} -> framebuffer {}x{} (dpr: {:.2f})",
                    cssWidth, cssHeight, fbWidth, fbHeight, dpr);


    // Already handled by the browser's CSS, no need to set it manually here.
    // emscripten_set_element_css_size("html", cssWidth, cssHeight);
}

bool WebWindow::consumeScaleChange() noexcept
{
    return std::exchange(m_ScaleChanged, false);
}

void WebWindow::clear(float r, float g, float b, float a) const noexcept
{
    if (!m_Handle)
        return;

    const Size fb = framebufferSizeOf(m_Handle.get());
    glViewport(0, 0, fb.width, fb.height);
    glClearColor(r, g, b, a);
    glClear(GL_COLOR_BUFFER_BIT);
}

void WebWindow::swapBuffers() const noexcept
{
    if (m_Handle)
        glfwSwapBuffers(m_Handle.get());
}

} // namespace Sortly
