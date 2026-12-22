// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Panels/IPanel.hpp"

namespace Sortly {

/// @brief metric table, comparison chart and the winner.
class SummaryPanel final : public IPanel
{
public:
    void draw(UiContext& ctx) override;

private:
    int m_ChartMetric = 0;
};

} // namespace Sortly
