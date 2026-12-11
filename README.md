<div align="center">
  <picture>
    <img width="320" alt="sortly-logo" src="docs/assets/sortly-logo.png">
  </picture>
  <div>
    <strong>Sorting Algorithm Visualizer built with C++</strong>
  </div>

  <div>
    Cross-platform • Precomputed visualization • Minimal UI • Educational & interactive
  </div>

  <br>

  <a href="https://dmsudev.github.io/Sortly/">
    <img src="https://img.shields.io/static/v1?label=Live%20Demo&message=Launch%20in%20Browser&color=128575&labelColor=131b26&style=flat&logo=webassembly&logoColor=4fdbbf" alt="Launch Live Demo">
  </a>
</div>

<div align="center">

<br>

![C++23](https://img.shields.io/badge/C%2B%2B-23-00599C?style=flat&logo=cplusplus&logoColor=white)
[![License MIT](https://img.shields.io/github/license/DMsuDev/Sortly?style=flat&logo=open-source-initiative&label=License&logoColor=white)](https://github.com/DMsuDev/Sortly/blob/main/LICENSE)
[![Sortly Version](https://img.shields.io/github/v/release/DMsuDev/Sortly?style=flat&label=Version&color=blue)](https://github.com/DMsuDev/Sortly/releases/latest)
[![Sortly Build](https://github.com/DMsuDev/Sortly/actions/workflows/sortly-build.yml/badge.svg?event=push)](https://github.com/DMsuDev/Sortly/actions/workflows/sortly-build.yml)

![Platforms](https://shields.io/badge/Platforms-Linux%20%7C%20macOS%20%7C%20Windows%20%7C%20WebAssembly-654FF0?style=flat&logo=webassembly&logoColor=white)

</div>

## Overview

**Sortly** is a modular **C++** sorting algorithm visualizer based on a precomputed step-by-step execution model.

It generates all intermediate states of sorting algorithms in advance and replays them through an interactive UI, enabling smooth visualization, comparison, and analysis of different techniques.

Built with **GLFW**, **OpenGL**, **Dear ImGui** and **ImPlot**, it focuses on clarity, extensibility, and ease of experimentation with sorting algorithms.

> [!NOTE]
> This project is currently under active development. The application is reasonably stable at this stage, but future releases may introduce significant changes.

<div align="center">
  <img width="760px" alt="Sortly comparing four sorting algorithms" src="docs/assets/preview.png">
  <p><sub><i>Comparing sorting algorithms side-by-side in the WebAssembly build</i></sub></p>
  <a href="https://dmsudev.github.io/Sortly/">
    <img src="docs/assets/demo-button.svg" alt="Launch Interactive Demo">
  </a>
</div>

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
