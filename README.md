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

**Sortly** is a sorting algorithm visualizer written in **C++**, for Windows, Linux, macOS and the browser. It is built on [sortrace](https://github.com/DMsuDev/sortrace), a library that runs each algorithm once and records what it does. Sortly plays that recording back, so you can pause it, step through it or run it in reverse.

It is built with **GLFW**, **OpenGL**, **Dear ImGui** and **ImPlot**.

> [!NOTE]
> This project is currently under active development. The application is reasonably stable at this stage, but future releases may introduce significant changes.

<div align="center">
  <img width="760px" alt="Sortly comparing four sorting algorithms" src="docs/assets/preview.png">
  <p><sub><i>Comparing sorting algorithms side-by-side in the desktop app</i></sub></p>
  <a href="https://dmsudev.github.io/Sortly/">
    <img src="docs/assets/demo-button.svg" alt="Launch Interactive Demo">
  </a>
</div>

## Features

- Watch one algorithm or compare up to four side by side, all sorting the same data. Bubble, cocktail, selection, insertion, quick, merge, heap and shell sort are included.
- See the array as bars, a line or a heatmap, where the color of each cell shows its value. Bars and cells can be drawn without gaps, and the line can fill the area under it.
- A new array comes in element by element behind a cursor, and the chart widens or narrows as its size changes.
- On large arrays, draw one of every 2, 4, 8 or 16 values, picking from each group the one the algorithm used last. The algorithm and its statistics still use all of them.
- Play, pause, stop and step forward or backward, at any speed from 1 to 100, on arrays of 16 to 1024 values. Above 64 values, each speed runs faster in proportion to the size of the array. Click or drag the timeline below the charts to jump to any step.
- Read comparisons, swaps, reads, writes, compute time and complexity for each algorithm. When you compare, a chart shows one metric at a time and a summary names the most efficient algorithm.
- Pick one of five themes (Dark, Light, Nord Dark, Nord Light, Sage Light) or [import your own](docs/CUSTOMIZATION.md#your-own-theme).
- Turn on preview mode to hide the panels and give the charts the whole window.
- Open the console, the shortcut list and the About box as separate windows.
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
| `B`          | Bars view                     |
| `L`          | Lines view                    |
| `H`          | Heatmap view                  |
| `F11`        | Toggle fullscreen (desktop)   |
| `Z`          | Toggle preview mode           |
| `Esc`        | Leave preview mode            |
| `` Ctrl+` `` | Open or close the console     |

## How it works

Sortly separates _computing_ a sort from _showing_ it. [sortrace](https://github.com/DMsuDev/sortrace) does the recording and the replay:

1. An algorithm runs once over a copy of the data and records every step as an operation (compare, swap, overwrite, pivot).
2. The recorder builds each operation from the real buffer, so recorded values never disagree with what happened.
3. A playback replays those operations over its own copy of the data, forward or backward, at any speed.

## Documentation

- [Install](docs/INSTALL.md): release packages and building from source.
- [Customize and extend](docs/CUSTOMIZATION.md): write a theme or change the app.
- [Contributing](CONTRIBUTING.md): how to send a change.

## Related projects

Sortly uses three libraries of mine. Each has its own repository.

<table>
  <tr>
    <td width="33%" align="center" valign="top">
      <a href="https://github.com/DMsuDev/sortrace">
        <img src="docs/assets/related/sortrace.png" alt="sortrace social preview">
      </a>
      <p><a href="https://github.com/DMsuDev/sortrace"><b>sortrace</b></a><br>Records and replays sorting algorithms. Every run in Sortly comes from it.</p>
    </td>
    <td width="33%" align="center" valign="top">
      <a href="https://github.com/DMsuDev/vigil">
        <img src="docs/assets/related/vigil.png" alt="vigil social preview">
      </a>
      <p><a href="https://github.com/DMsuDev/vigil"><b>vigil</b></a><br>Logging, assertions and crash handling. It feeds Sortly's console.</p>
    </td>
    <td width="33%" align="center" valign="top">
      <a href="https://github.com/DMsuDev/foundry">
        <img src="docs/assets/related/foundry.png" alt="foundry social preview">
      </a>
      <p><a href="https://github.com/DMsuDev/foundry"><b>foundry</b></a><br>Small C++17 utilities, such as scope guards and version parsing.</p>
    </td>
  </tr>
</table>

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
