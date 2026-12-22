// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Kit/Texture.hpp"

namespace Sortly::ui
{
    namespace textures { inline Texture Logo; }

    /// @brief Uploads embedded UI textures to the GPU. Requires an active GL/WebGL context.
    void loadTextures();

    /// @brief Releases all GPU textures. Must be called before destroying the GL context.
    void unloadTextures() noexcept;

} // namespace Sortly::ui
