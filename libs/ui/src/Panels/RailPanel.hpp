// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Panels/IPanel.hpp"

namespace Sortly {

/// @brief Strip of section icons down the whole left edge. It is part of the frame, so it looks the
/// same with nothing open.
class RailPanel final : public IPanel
{
public:
    void draw(UiContext& ctx) override;
};

} // namespace Sortly
