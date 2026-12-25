// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Layout/DockLayout.hpp"

namespace Sortly::ui::layout {

DockMode dockMode(float width, const DockWidths& widths, float barMinWidth)
{
    if (width >= widths.full + barMinWidth)
        return DockMode::Full;
    return width >= widths.folded + barMinWidth ? DockMode::Folded : DockMode::TwoRows;
}

} // namespace Sortly::ui::layout
