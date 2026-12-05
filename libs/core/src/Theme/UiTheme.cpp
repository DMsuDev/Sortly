// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Theme/UiTheme.hpp"
#include "Sortly/Theme/ThemeManager.hpp"
#include "Sortly/System.hpp"

#include <vigil/logging/log_system.h>

namespace Sortly::ui {

void applyTheme()
{
    registerThemeHandlers();

    if (const auto dir = System::findAsset("themes"))
        ThemeManager::loadDirectory(*dir);
    else
        VIGIL_LOG_WARN("assets/themes not found: using the library defaults");

    if (!ThemeManager::changeTheme("Dark"))
        VIGIL_LOG_WARN("No 'Dark' theme available");
}

} // namespace Sortly::ui
