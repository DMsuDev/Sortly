// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace Sortly::Platform {

    /// @brief Initializes the window, graphics context, and UI backend.
    [[nodiscard]] bool init(int width, int height, const char* title, int minWidth, int minHeight);

    /// @brief Tears down the UI backend and destroys the window. Safe to call repeatedly.
    void shutdown() noexcept;

    void pollEvents() noexcept;
    void waitEvents() noexcept;

    /// @brief Like waitEvents(), but returns after @p seconds at the latest.
    void waitEventsFor(double seconds) noexcept;

    /// @brief Clears the framebuffer and starts a new UI frame.
    void beginFrame(float r, float g, float b, float a);

    /// @brief Renders the UI draw data and swaps buffers.
    void endFrame();

    /// @brief Rebuilds fonts and theme after a display scale change. Call between frames.
    void rescale();

    [[nodiscard]] bool isCloseRequested() noexcept;
    [[nodiscard]] bool isMinimized() noexcept;
    [[nodiscard]] bool isMaximized() noexcept;
    [[nodiscard]] bool isFullscreen() noexcept;

    /// @brief True when the platform supports toggling fullscreen from the UI (false on Web).
    [[nodiscard]] bool canToggleFullscreen() noexcept;

    /// @brief True when the OS or browser manages the window frame (Wayland, Web, SORTLY_NATIVE_FRAME).
    [[nodiscard]] bool hasNativeFrame() noexcept;

    /// @brief True while the pointer is on a border that resizes the window.
    [[nodiscard]] bool isOnResizeEdge() noexcept;

    /// @brief Returns true once after the display scale changed.
    [[nodiscard]] bool consumeScaleChange() noexcept;

    void requestClose() noexcept;
    void minimize() noexcept;
    void toggleMaximize() noexcept;
    void toggleFullscreen() noexcept;
    void beginWindowDrag() noexcept;

    /// @brief Minimizes one of the app's other windows; @p handle is its viewport's PlatformHandle.
    void minimizeWindow(void* handle) noexcept;

    /// @brief Asks the user for a theme file (.json). Its text arrives through takeThemeFile().
    void requestThemeFile();

    /// @brief The text of the chosen file, once: empty when it could not be read, and cut one byte
    /// past ThemeManager::kMaxThemeBytes. No value while there is nothing new.
    [[nodiscard]] std::optional<std::string> takeThemeFile();

    /// @brief Where imported themes are kept; none where they last only for the run.
    [[nodiscard]] std::optional<std::filesystem::path> userThemesDirectory();

} // namespace Sortly::Platform
