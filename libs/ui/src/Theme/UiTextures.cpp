// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Theme/UiTextures.hpp"
#include "Sortly/Logo.hpp"

namespace Sortly::ui {

void loadTextures() {
    textures::Logo = Texture::fromMemory(Sortly::embedded::kLogo);
}

void unloadTextures() noexcept {
    textures::Logo = {};
}

} // namespace Sortly::ui
