// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/Theme/UiTheme.hpp"
#include "Sortly/Theme/BuiltinThemes.hpp" // Generated builtin themes
#include "Sortly/Theme/ThemeManager.hpp"
#include "Sortly/System.hpp"

#include <string>
#include <string_view>

namespace Sortly::ui {

void applyTheme()
{
    registerThemeHandlers();

    for (std::string_view json : kBuiltinThemes)
        ThemeManager::addBuiltInTheme(std::string(json));

    if (const auto dir = System::findAsset("themes"))
        ThemeManager::loadDirectory(*dir);

    ThemeManager::changeTheme("Dark");
}

} // namespace Sortly::ui
