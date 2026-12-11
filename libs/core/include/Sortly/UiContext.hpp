// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/RunController.hpp"
#include "Sortly/RunSettings.hpp"
#include "Sortly/Animation/RunVisuals.hpp"

namespace Sortly {

struct UiContext
{
    RunSettings& settings;
    RunController& run;
    RunVisuals& visuals;

    float width = 0.0f;
};

} // namespace Sortly
