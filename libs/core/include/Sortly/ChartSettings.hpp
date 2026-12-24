// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

namespace Sortly {

/// @brief How the charts look. It does not change what the algorithms do, so changing it never
/// rebuilds the runs.
struct ChartSettings
{
    bool barGap = true; ///< Space between neighboring bars.
};

} // namespace Sortly
