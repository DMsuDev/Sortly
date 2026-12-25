// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Layout/DockLayout.hpp"
#include "Sortly/Panels/IPanel.hpp"
#include "Sortly/Widgets/Timeline.hpp"

namespace Sortly {

/// @brief The playback bar under the charts.
class DockPanel final : public IPanel
{
public:
    void draw(UiContext& ctx) override;
    [[nodiscard]] float preferredHeight(float width, bool compact) const override;

    /// @return What the last draw() fitted.
    [[nodiscard]] ui::layout::DockMode mode() const { return m_Mode; }

private:
    ui::Timeline         m_Timeline;
    ui::layout::DockMode m_Mode = ui::layout::DockMode::Full;
};

} // namespace Sortly
