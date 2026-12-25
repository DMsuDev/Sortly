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

    /// @return Height a Bottom panel asks for at @p width, in screen pixels; 0 keeps its PanelSpec.
    [[nodiscard]] virtual float preferredHeight(float /*width*/, bool /*compact*/) const { return 0.0f; }
};

} // namespace Sortly
