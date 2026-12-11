// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <memory>

struct GLFWwindow;

namespace Sortly {

/// @brief Owns GLFW, the HTML5 canvas WebGL2 context, resize sync, and DPR scaling.
class WebWindow final
{
public:
    WebWindow() = default;
    ~WebWindow() { destroy(); }

    WebWindow(const WebWindow&)            = delete;
    WebWindow& operator=(const WebWindow&) = delete;

    [[nodiscard]] bool create(int width, int height, const char* title);
    void destroy() noexcept;

    void pollEvents() noexcept;
    void clear(float r, float g, float b, float a) const noexcept;
    void swapBuffers() const noexcept;

    [[nodiscard]] bool isFullscreen() const noexcept { return m_Fullscreen; }
    void setFullscreenState(bool fullscreen) noexcept { m_Fullscreen = fullscreen; }

    [[nodiscard]] GLFWwindow* handle() const noexcept { return m_Handle.get(); }
    [[nodiscard]] float uiScale() const noexcept { return m_UiScale; }
    [[nodiscard]] bool consumeScaleChange() noexcept;

    /// @brief Called from browser resize / fullscreen callbacks to match viewport size and DPR.
    void syncCanvasSize() noexcept;

private:
    struct Deleter
    {
        void operator()(GLFWwindow* window) const noexcept;
    };

    std::unique_ptr<GLFWwindow, Deleter> m_Handle;
    float m_UiScale      = 1.0f;
    bool  m_ScaleChanged = false;
    bool  m_Fullscreen   = false;
};

} // namespace Sortly
