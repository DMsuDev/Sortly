// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <imgui.h>

#include <cstdint>
#include <span>

namespace Sortly::ui {

/// @brief Move-only owner of a GPU texture. Requires a current graphics context,
/// both when it is created and when it is destroyed.
class Texture {
public:
    Texture() = default;
    ~Texture() { release(); }

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    /// @brief Decodes an encoded image (PNG, JPEG...) from memory and uploads it.
    /// @return An empty texture (!valid()) on failure.
    [[nodiscard]] static Texture fromMemory(std::span<const unsigned char> encoded);

    [[nodiscard]] bool valid() const noexcept { return m_handle != 0; }
    [[nodiscard]] ImVec2 size() const noexcept { return m_size; }
    [[nodiscard]] ImTextureID id() const noexcept { return static_cast<ImTextureID>(m_handle); }

private:
    void release() noexcept;

    uint32_t m_handle = 0;
    ImVec2 m_size{};
};

} // namespace Sortly::ui
