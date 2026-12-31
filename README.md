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

**Sortly** is a sorting algorithm visualizer written in **C++** for Windows, Linux, macOS and the browser. It uses [sortrace](https://github.com/DMsuDev/sortrace), a library that runs each algorithm once and records what it does. Sortly plays that recording back, so you can pause it, step through it or run it in reverse.

The interface is made with **GLFW**, **OpenGL**, **Dear ImGui** and **ImPlot**. To download Sortly or build it from source, see the [install guide](docs/INSTALL.md).

> [!NOTE]
> Sortly is under active development. It is reasonably stable, but future releases may bring significant changes.

<div align="center">
  <img width="900px" alt="Animation: four algorithms are selected and played, the charts switch to the Heatmap view and the theme changes twice" src="docs/assets/sortly-demo.webp">
  <p><sub><i>Comparing sorting algorithms side by side</i></sub></p>
  <a href="https://dmsudev.github.io/Sortly/">
    <img src="docs/assets/demo-button.svg" alt="Launch Interactive Demo">
  </a>
</div>

## Features

A column beside the charts lists the algorithms, with the array size and New array under them. The strip down the left edge opens Results and Appearance, with the console, the keyboard shortcuts and About at its foot, each in a floating window over the charts. In a short window, what does not fit goes behind More.

### Compare algorithms

- Choose from one to four of bubble, cocktail, selection, insertion, quick, merge, heap and shell sort. The list shows the complexity of each, and a chosen one keeps its color.
- Each card shows the comparisons, swaps, reads, writes and compute time of its run, and marks the best values when you compare. Results puts them side by side and names the most efficient algorithm.

### Control the playback

- Play, pause, go back to the start, or step forward and backward, at any speed from 1 to 100.
- Click or drag the timeline to jump to any step. It marks where each algorithm finishes.
- Sort arrays of 16 to 1024 values. With the column hidden, the size moves to the playback bar, and when the bar runs short of room, speed and size move behind a button.

### Change the view

- See the array as bars, a line or a heatmap, where the color of each cell shows its value.
- Draw bars and cells without gaps, or fill the area under the line.
- Choose a subtle, medium or intense glow, whatever the theme.
- Watch a new array come in element by element, and the chart widen or narrow as its size changes.
- Draw fewer elements to keep large arrays easy to read.
- Use it on a phone or in a narrow window, where one menu button replaces the side buttons and the column.

## Themes

Sortly comes with five themes: Dark, Light, Nord Dark, Nord Light and Sage Light. Click the logo to switch to the next one. To make your own and import it, see the [customization guide](docs/CUSTOMIZATION.md#your-own-theme).

<div align="center">
  <img width="900px" alt="The same comparison in the five built-in themes" src="docs/assets/sortly-themes.png">
</div>

## Keyboard shortcuts

| Keys         | Action                        |
| ------------ | ----------------------------- |
| `Space`      | Play or pause every algorithm |
| `Left`       | Step back                     |
| `Right`      | Step forward                  |
| `R`          | Back to the start             |
| `N`          | New array                     |
| `B`          | Bars view                     |
| `L`          | Lines view                    |
| `H`          | Heatmap view                  |
| `F11`        | Toggle fullscreen (desktop)   |
| `Z`          | Show or hide the side column  |
| `Esc`        | Close the floating window     |
| `` Ctrl+` `` | Open or close the console     |

In a narrow window there is no column, and `Z` opens or closes the last section.

## How it works

Sortly separates _computing_ a sort from _showing_ it. [sortrace](https://github.com/DMsuDev/sortrace) does the recording and the replay:

```mermaid
flowchart LR
    A[Array] --> B[Algorithm runs once] --> C[Recorded operations] <--> D[Playback] --> E[Charts and statistics]
```

1. An algorithm runs once over a copy of the data and records every step as an operation (compare, swap, overwrite, pivot).
2. The recorder builds each operation from the real buffer, so recorded values never disagree with what happened.
3. A playback replays those operations over its own copy of the data, forward or backward, at any speed.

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
