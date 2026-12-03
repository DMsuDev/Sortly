// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

struct GLFWwindow;

namespace Sortly {

/// @brief ImGui and ImPlot contexts plus their GLFW/OpenGL3 backends.
/// Must be destroyed before the window whose GL context it uses.
class ImGuiBackend final
{
public:
    ImGuiBackend() = default;
    ~ImGuiBackend() { shutdown(); }

    ImGuiBackend(const ImGuiBackend&)            = delete;
    ImGuiBackend& operator=(const ImGuiBackend&) = delete;

    /// @brief The GL context of `window` must be current. On failure nothing stays alive.
    [[nodiscard]] bool init(GLFWwindow* window);

    /// @brief Tears down only what was built, newest first. Safe to call repeatedly.
    void shutdown() noexcept;

    /// @brief Rebuilds fonts and theme for a new display scale. Call between frames, never inside one.
    void rescale();

    /// @brief Prepares ImGui for a new frame. Must be called before any ImGui drawing commands.
    void beginFrame();

    /// @brief ImGui::Render() followed by the OpenGL3 draw call.
    void endFrame();

    [[nodiscard]] bool isReady() const noexcept { return m_Stage == Stage::OpenGlBackend; }

private:
    // Records how far init() got, so shutdown() undoes only what was built.
    enum class Stage { None, ImGui, ImPlot, GlfwBackend, OpenGlBackend };

    Stage m_Stage = Stage::None;
};

} // namespace Sortly
