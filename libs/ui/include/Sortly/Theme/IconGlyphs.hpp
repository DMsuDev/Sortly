// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include <imgui.h>

#include <cstdint>
#include <span>

namespace Sortly::ui {

/// @brief Moves each icon merged into @p font to the middle of its advance, level with the
/// text's capitals. Call it after the atlas is built.
void centerIconGlyphs(ImFont& font, std::span<const std::uint16_t> codepoints);

} // namespace Sortly::ui
