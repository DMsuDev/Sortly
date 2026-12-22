// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "AppIcon.hpp"

#include "Sortly/AppIcon128.hpp"
#include "Sortly/AppIcon256.hpp"
#include "Sortly/AppIcon64.hpp"

#include <GLFW/glfw3.h>
#include <stb_image.h>

#include <array>
#include <span>

namespace Sortly {

void setAppIcon(GLFWwindow* window) noexcept
{
    // Windows takes it from the GLFW_ICON resource, macOS from the bundle, and Wayland has none.
    if (glfwGetPlatform() != GLFW_PLATFORM_X11)
        return;

    const std::array<std::span<const unsigned char>, 3> files{ embedded::kAppIcon64,
                                                               embedded::kAppIcon128,
                                                               embedded::kAppIcon256, };
    std::array<GLFWimage, 3> images{};
    std::size_t decoded = 0;

    for (const std::span<const unsigned char> file : files)
    {
        GLFWimage& image    = images[decoded];
        int        channels = 0;
        image.pixels = stbi_load_from_memory(file.data(), static_cast<int>(file.size()),
                                             &image.width, &image.height, &channels, STBI_rgb_alpha);
        if (image.pixels)
            ++decoded;
    }

    if (decoded > 0)
        glfwSetWindowIcon(window, static_cast<int>(decoded), images.data()); // GLFW copies the pixels.

    for (const GLFWimage& image : images)
        stbi_image_free(image.pixels);
}

} // namespace Sortly
