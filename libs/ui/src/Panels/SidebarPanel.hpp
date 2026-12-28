// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Panels/IPanel.hpp"

namespace Sortly {

/// @brief Column beside the rail with what defines a run: the algorithms and the array. Which of the
/// two it holds is up to the distribution.
class SidebarPanel final : public IPanel
{
public:
    void draw(UiContext& ctx) override;
};

} // namespace Sortly
