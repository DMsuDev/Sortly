<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/assets/sortly-header-dark.svg">
    <img width="760px" alt="Sortly - Sorting Algorithm Visualizer" src="docs/assets/sortly-header-light.svg">
  </picture>
</div>

<div align="center">

<br>

[![License MIT](https://img.shields.io/github/license/DMsuDev/Sortly?style=flat&logo=open-source-initiative&label=License&logoColor=white)](https://github.com/DMsuDev/Sortly/blob/main/LICENSE)
[![Sortly Version](https://img.shields.io/github/v/release/DMsuDev/Sortly?style=flat&label=Version&color=blue)](https://github.com/DMsuDev/Sortly/releases/latest)
[![Sortly Build](https://github.com/DMsuDev/Sortly/actions/workflows/sortly-build.yml/badge.svg?event=push)](https://github.com/DMsuDev/Sortly/actions/workflows/sortly-build.yml)

![Platforms](https://shields.io/badge/Platforms-Linux%20%7C%20macOS%20%7C%20Windows%20%7C%20WebAssembly-654FF0?style=flat&logo=webassembly&logoColor=white)

</div>

## Overview

**Sortly** is a sorting algorithm visualizer written in **C++**, for Windows, Linux, macOS and the browser. Each algorithm sorts once while Sortly records what it does, and the interface plays that recording back.

It is built with **GLFW**, **OpenGL**, **Dear ImGui** and **ImPlot**.

> [!NOTE]
> This project is currently under active development. The application is reasonably stable at this stage, but future releases may introduce significant changes.

<div align="center">
  <img width="760px" alt="Sortly comparing four sorting algorithms" src="docs/assets/preview.png">
  <p><sub><i>Comparing sorting algorithms side-by-side in the WebAssembly build</i></sub></p>
  <a href="https://dmsudev.github.io/Sortly/">
    <img src="docs/assets/demo-button.svg" alt="Launch Interactive Demo">
  </a>
</div>

## Features

- Watch one algorithm or compare up to four side by side, all sorting the same data. Bubble, cocktail, selection, insertion, quick, merge, heap and shell sort are included.
- Play, pause, stop and step forward or backward, at 0.25x to 64x, on arrays of 16 to 512 values.
- Read comparisons, swaps, reads, writes, compute time and complexity for each algorithm. When you compare, a chart shows one metric at a time and a summary names the most efficient algorithm.
- Pick one of five themes (Dark, Light, Nord Dark, Nord Light, Sage Light) or [import your own](#your-own-theme).
- Turn on preview mode to hide the panels and give the charts the whole window.
- Open the console, the settings, the shortcut list and the About box as separate windows.
- Use it on a phone or a narrow window, where the panels become tabs.

On the desktop, the separate windows can be moved outside the main one. In the browser, and on Linux with Wayland, they float inside it.

### Keyboard shortcuts

| Keys         | Action                        |
| ------------ | ----------------------------- |
| `Space`      | Play or pause every algorithm |
| `Left`       | Step back                     |
| `Right`      | Step forward                  |
| `R`          | Rebuild the runs              |
| `N`          | New array                     |
| `F11`        | Toggle fullscreen (desktop)   |
| `Z`          | Toggle preview mode           |
| `Esc`        | Leave preview mode            |
| `` Ctrl+` `` | Open or close the console     |
| `Ctrl+,`     | Open or close the settings    |

### Your own theme

A theme is a JSON file with a `name`. With `base` it starts from another theme, so it only needs the colors it changes:

```json
{
  "name": "Plum",
  "base": "Dark",
  "colors": { "sortly": { "accent": "#C792EAFF" } }
}
```

Load it with **Themes > Import theme...**. [`assets/themes/dark.json`](assets/themes/dark.json) lists every color.

The desktop app keeps a copy, so the theme is there the next time:

| System  | Folder                                                         |
| ------- | -------------------------------------------------------------- |
| Windows | `%APPDATA%\Sortly\themes`                                      |
| Linux   | `$XDG_CONFIG_HOME/sortly/themes`, or `~/.config/sortly/themes` |
| macOS   | `~/Library/Application Support/Sortly/themes`                  |

In the browser an imported theme lasts until you close the page. A theme name can have up to 40 characters, cannot contain path characters and cannot replace a built-in theme.

## How it works

Sortly separates _computing_ a sort from _showing_ it:

1. An algorithm runs once over a copy of the data and records every step as an operation (compare, swap, overwrite, pivot).
2. The recorder builds each operation from the real buffer, so recorded values never disagree with what happened.
3. A playback replays those operations over its own copy of the data, forward or backward, at any speed.

## Building

You need CMake 3.28 or newer, a C++23 compiler and the submodules:

```bash
git clone --recursive https://github.com/DMsuDev/Sortly.git
```

| Platform    | Also needs                                             |
| ----------- | ------------------------------------------------------ |
| Windows     | Visual Studio 2026, or Ninja in an MSVC x64 shell      |
| Linux       | Ninja and the X11, Wayland and OpenGL packages below   |
| macOS       | Ninja                                                  |
| WebAssembly | Ninja and the [Emscripten SDK](https://emscripten.org) |

On Ubuntu or Debian:

```bash
sudo apt-get install build-essential cmake git pkg-config ninja-build \
  libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev \
  libgl1-mesa-dev libwayland-dev libxkbcommon-dev
```

### Desktop

```bash
# Windows with Visual Studio
cmake --preset windows-vs-dev
cmake --build --preset windows-vs-dev-debug
ctest --preset windows-vs-dev-debug

# Linux (use macos-dev on macOS)
cmake --preset linux-dev
cmake --build --preset linux-dev-release
ctest --preset linux-dev-release
```

The program is written to `build/<preset>/bin/<Debug or Release>/`.

### WebAssembly

Set the `EMSDK` environment variable, then:

```bash
cmake --preset web-dev
cmake --build --preset web-dev-debug
```

Serve the folder with any static server, for example `python -m http.server 8080 --directory build/web-dev/bin/Debug`, and open `http://localhost:8080`. On Windows, `.\scripts\serve_web.bat` does the same with Emscripten's `emrun`.

### Presets

| Preset            | What it is for                                            |
| ----------------- | --------------------------------------------------------- |
| `<platform>-dev`  | Day to day work, with unit tests                          |
| `<platform>-ci`   | Warnings are errors; Ninja presets also run clang-tidy    |
| `<platform>-dist` | Optimized build without tests, the one that gets released |

There is no `ci` preset for the web. On Linux, `linux-ci` needs Clang 19 or newer, because clang-tidy cannot read GCC's flags:

```bash
cmake --preset linux-ci -DCMAKE_C_COMPILER=clang-19 -DCMAKE_CXX_COMPILER=clang++-19
```

To build it with GCC, add `-DSORTLY_ENABLE_CLANG_TIDY=OFF` instead.

## Customizing and extending

Logic lives in `libs/core`, which has no ImGui, and the interface in `libs/ui`.

| To add or change            | Edit                                                                                                                 |
| --------------------------- | -------------------------------------------------------------------------------------------------------------------- |
| A built-in theme            | A JSON file in `assets/themes/`, up to 16,000 bytes                                                                  |
| A palette color             | `Theme/Palette.hpp` and `Palette.cpp` in `libs/ui`, in the same order, keeping `Count` last                          |
| A menu option               | `buildMenus()` in `libs/core/src/Menu/MenuModel.cpp`                                                                 |
| An action and its shortcut  | `AppCommand` in `Commands.hpp`, its case in `Commands.cpp` and `GuiApplication.cpp`, and `libs/ui/src/Shortcuts.cpp` |
| A workspace panel           | An `IPanel` in `libs/ui/src/Panels/` and one `m_Workspace.add()` in `GuiApplication.cpp`                             |
| A separate window           | A function that draws inside `ui::ToolWindow`, plus the command and menu option that open it                         |
| Sizes and the narrow layout | `libs/core/include/Sortly/Layout/Metrics.hpp`                                                                        |
| A sorting algorithm         | The [sortrace](https://github.com/DMsuDev/sortrace) repository, then update the submodule                            |

## Contributing

Issues and pull requests are welcome. If you plan a big change, please open an issue first.

- Commits follow [Conventional Commits](https://www.conventionalcommits.org/) (`feat`, `fix`, `refactor`, ...).
- Install the [pre-commit](https://pre-commit.com) hooks with `pre-commit install --hook-type pre-commit --hook-type commit-msg`.

## License

This project is licensed under the **MIT License**.<br>
See the [LICENSE](LICENSE) file for more information.

## Notices

Sortly bundles the following fonts in [`assets/fonts/`](assets/fonts). The license text of each one is shipped next to the fonts, in [`assets/fonts/licenses/`](assets/fonts/licenses).

| Component        | Files                                     | License                          | License file                                                           |
| ---------------- | ----------------------------------------- | -------------------------------- | ---------------------------------------------------------------------- |
| Inter            | `Inter-Regular.ttf`, `Inter-SemiBold.ttf` | SIL Open Font License 1.1        | [`Inter-license.txt`](assets/fonts/licenses/Inter-license.txt)         |
| JetBrains Mono   | `JetBrainsMono-Medium.ttf`                | SIL Open Font License 1.1        | [`JetBrainsMono-OFL.txt`](assets/fonts/licenses/JetBrainsMono-OFL.txt) |
| Lucide icon font | `lucide.ttf`                              | ISC (portions MIT, from Feather) | [`Lucide-LICENSE.txt`](assets/fonts/licenses/Lucide-LICENSE.txt)       |
