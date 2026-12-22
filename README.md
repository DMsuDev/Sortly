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

Sortly uses **CMake Presets** (CMake 3.28+) for both desktop and WebAssembly targets:

### Desktop (Windows / Linux / macOS)

```bash
# Configure and build (example: Windows VS 2026 or Linux Ninja)
cmake --preset windows-vs-dev
cmake --build --preset windows-vs-dev-debug

# Run unit tests
ctest --preset windows-vs-dev-debug
```

### WebAssembly (Emscripten)

Requires the [Emscripten SDK](https://emscripten.org) (`EMSDK` environment variable configured):

```bash
cmake --preset web-dev
cmake --build --preset web-dev-debug

# Serve locally on Windows (http://localhost:8080)
.\scripts\serve_web.bat
```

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
