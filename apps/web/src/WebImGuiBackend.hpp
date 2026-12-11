// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

struct GLFWwindow;

namespace Sortly {

/// @brief ImGui and ImPlot contexts plus their GLFW/OpenGL ES 3 backends.
class WebImGuiBackend final
{
public:
    WebImGuiBackend() = default;
    ~WebImGuiBackend() { shutdown(); }

    WebImGuiBackend(const WebImGuiBackend&)            = delete;
    WebImGuiBackend& operator=(const WebImGuiBackend&) = delete;

    [[nodiscard]] bool init(GLFWwindow* window);
    void shutdown() noexcept;

    void rescale();
    void beginFrame();
    void endFrame();

    [[nodiscard]] bool isReady() const noexcept { return m_Stage == Stage::OpenGlBackend; }

private:
    enum class Stage { None, ImGui, ImPlot, GlfwBackend, OpenGlBackend };

    Stage m_Stage = Stage::None;
};

} // namespace Sortly
