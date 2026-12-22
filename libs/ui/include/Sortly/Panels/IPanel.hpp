// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/UiContext.hpp"

namespace Sortly {

/// @brief A section of the workspace. It only draws its own content: WorkspaceLayout places it,
/// and UiContext carries the size it was given.
class IPanel
{
public:
    virtual ~IPanel() = default;

    virtual void draw(UiContext& ctx) = 0;
};

} // namespace Sortly
