// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include <Sortly/Kit/Texture.hpp>

#include <foundry/memory/scope_guard.h>
#include <vigil/logging/log_system.h>

#include <stb_image.h>

#ifdef __EMSCRIPTEN__
    #include <GLES3/gl3.h>
#else
    // Reuses Dear ImGui's internal GL loader so core does not link OpenGL or GLFW.
    // Symbols are provided by imgui_impl_opengl3.cpp, linked by each app, and are
    // valid only after ImGui_ImplOpenGL3_Init().
    #include <imgui_impl_opengl3_loader.h>
    #ifndef GL_UNPACK_ALIGNMENT
        #define GL_UNPACK_ALIGNMENT 0x0CF5
    #endif
#endif

#include <utility>

#ifndef GL_CLAMP_TO_EDGE
    #define GL_CLAMP_TO_EDGE 0x812F // missing from the Windows OpenGL 1.1 header
#endif

namespace Sortly::ui {

Texture::Texture(Texture&& other) noexcept
    : m_handle(std::exchange(other.m_handle, 0u))
    , m_size(std::exchange(other.m_size, {})) {}

Texture& Texture::operator=(Texture&& other) noexcept {
    if (this != &other) {
        release();
        m_handle = std::exchange(other.m_handle, 0u);
        m_size = std::exchange(other.m_size, {});
    }
    return *this;
}

Texture Texture::fromMemory(std::span<const unsigned char> encoded) {
    if (encoded.empty()) {
        VIGIL_LOG_WARN("Cannot create texture from an empty buffer");
        return {};
    }

    int width = 0, height = 0, channels = 0;
    unsigned char* pixels = stbi_load_from_memory(
        encoded.data(), static_cast<int>(encoded.size()), &width, &height, &channels, 4);

    if (!pixels) {
        VIGIL_LOG_WARN("Failed to decode texture from memory: {}", stbi_failure_reason());
        return {};
    }

    FOUNDRY_SCOPE_EXIT { stbi_image_free(pixels); };

    GLuint handle = 0;
    glGenTextures(1, &handle);
    if (handle == 0) {
        VIGIL_LOG_ERROR("Failed to allocate OpenGL texture handle");
        return {};
    }

    GLint previousTexture = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);

    GLint previousAlignment = 4;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousAlignment);

    glBindTexture(GL_TEXTURE_2D, handle);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    glPixelStorei(GL_UNPACK_ALIGNMENT, previousAlignment);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));

    Texture texture;
    texture.m_handle = handle;
    texture.m_size = ImVec2(static_cast<float>(width), static_cast<float>(height));
    return texture;
}

void Texture::release() noexcept {
    if (m_handle != 0) {
        glDeleteTextures(1, &m_handle);
        m_handle = 0;
    }
    m_size = {};
}

} // namespace Sortly::ui
