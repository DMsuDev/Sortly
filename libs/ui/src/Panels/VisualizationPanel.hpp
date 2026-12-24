// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Panels/IPanel.hpp"
#include "Sortly/Widgets/Timeline.hpp"

namespace Sortly {

class VisualizationPanel final : public IPanel
{
public:
    void draw(UiContext& ctx) override;

private:
    ui::Timeline m_Timeline;
};

} // namespace Sortly
