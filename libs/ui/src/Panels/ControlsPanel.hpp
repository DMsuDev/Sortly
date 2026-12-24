// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Panels/IPanel.hpp"

namespace Sortly {

class ControlsPanel final : public IPanel
{
public:
    void draw(UiContext& ctx) override;

private:
    float m_FooterHeight = 200.0f; // Pinned controls; replaced by the measured height after the first frame.
    float m_Packing      = 0.0f;   // How tight the settings are drawn to fit without scrolling, 0 to 1.
};

} // namespace Sortly
