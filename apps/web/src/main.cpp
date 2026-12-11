// Copyright (c) 2026 Dayron Mustelier (@DMsuDev)
// SPDX-License-Identifier: MIT

#include "Sortly/GuiApplication.hpp"

#include <emscripten.h>

int main()
{
    Sortly::GuiApplication app;
    if (!app.init())
        return 1;

    // simulate_infinite_loop = true keeps `app` alive on the stack for the entire page lifetime.
    emscripten_set_main_loop_arg([](void* userData) {
        static_cast<Sortly::GuiApplication*>(userData)->tickFrame();
    }, &app, 0, true);

    return 0;
}
