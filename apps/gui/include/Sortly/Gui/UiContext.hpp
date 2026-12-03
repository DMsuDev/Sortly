// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#pragma once

#include "Sortly/Gui/RunController.hpp"
#include "Sortly/Gui/RunSettings.hpp"
#include "Sortly/Gui/Animation/RunVisuals.hpp"

namespace Sortly {

struct UiContext
{
    RunSettings& settings;
    RunController& run;
    RunVisuals& visuals;

    float width = 0.0f;
};

} // namespace Sortly
