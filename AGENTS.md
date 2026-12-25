# AGENTS.md

Instructions for AI agents working on Sortly. The mandatory rules are in [Workflow & Skills](#workflow--skills) and [Git & Quality Rules](#git--quality-rules).

## Project Overview

Sortly is a sorting algorithm visualizer for desktop (Windows, Linux, macOS) and web (WebAssembly). Each algorithm runs once and records its operations; the UI then replays that recording forward or backward.

- **Language:** C++23, compiler extensions off, no C++ modules.
- **Build:** CMake 3.28+ with presets.
- **UI:** Dear ImGui, ImPlot, GLFW, OpenGL (WebGL 2 on web).
- **Own libraries (submodules):** `sortrace` (algorithms, recording, playback), `foundry` (utilities), `vigil` (logging).
- **Other dependencies:** nlohmann/json and stb_image (vendored), GoogleTest 1.17.0 (fetched at configure time).

## Architecture

The code is split into two static libraries. `libs/core` (`Sortly::Core`) holds logic and models and links no ImGui, GLFW or OpenGL. `libs/ui` (`Sortly::Ui`) holds the interface and builds on it.

| Component | Library | Responsibility |
| --- | --- | --- |
| `SessionManager` | core | Builds a `sortrace` session: algorithm, dataset and seed |
| `RunController` | core | Owns the runs. Computes recordings within a per-frame time budget and drives playback |
| `Model/`, `RunSettings` | core | Run data, metrics, comparison, number formatting, user settings |
| `Animation/` | core | Bar motion, visual state and tweens |
| `Menu/Sections`, `Commands.hpp` | core | The sections of the side bar and menu, and the commands that buttons and shortcuts post |
| `Layout/` | core | Panel positions, floating window placement, the playback bar mode and what the top bar names, computed from plain numbers. Sizes are in `Metrics.hpp` |
| `GuiApplication` | ui | Main loop, execution of `AppCommand`s |
| `Platform` (`Platform.hpp`) | ui | Window, input and frame interface. Implemented by `DesktopBackend.cpp` and `WebBackend.cpp` |
| `Panels/` | ui | `Shell` (the workspace and its floating windows), the panels, and the section contents in `Panels/Sections/` |
| `Widgets/`, `Kit/` | ui | Composite widgets, and basic primitives such as the floating window, buttons and effects |
| `Layout/WorkspaceLayout` | ui | Places the panels with ImGui |
| `Theme/` | ui | Palette, fonts, themes, textures |
| `ImGuiBackend` | ui | ImGui and ImPlot contexts and their GLFW/OpenGL3 backends, shared by both apps |

Frame order (`GuiApplication::tickFrame()`): poll events → rescale if the display scale changed → theme update → execute posted commands → `RunController::update()` → visuals update → `renderFrame()`.

Rules that hold the design together:

- Neither library depends on `apps/`, and `libs/core` never depends on `libs/ui`. Platform-specific code goes behind `Platform.hpp`; a new function there needs both a desktop and a web implementation.
- Computation stays separate from rendering. Logic goes in `libs/core`, where including ImGui does not compile.
- Panels post an `AppCommand` and `GuiApplication` executes it at the start of the next frame. New runs are queued with `requestStart()` and applied on the next `update()`, so sessions never change mid-frame.
- Panels draw their own content only. The workspace layout decides their position.
- All algorithms in a run sort the same dataset (same seed).
- Use the aliases in `SortTypes.hpp` (`SortValue`, `SortSession`, ...) instead of `sortrace::...<int>`.

## Repository Structure

```txt
apps/desktop/          Native app: main, GLFW window, theme file dialog, icons
apps/web/              Emscripten app: main, HTML shell, public files
libs/core/             Logic and models: include/Sortly/ and src/
libs/ui/               Interface: include/Sortly/, src/ (private headers in src/Panels/), resources/
tests/core/            Tests of Sortly::Core (test_*.cpp)
tests/ui/              Tests of Sortly::Ui
cmake/dependencies/    Third-party setup (core, gui, gtest)
cmake/helpers/         build_helpers.cmake, test_helpers.cmake
docs/                  INSTALL.md, CUSTOMIZATION.md and the README images in docs/assets/
assets/                Fonts, built-in themes (JSON), branding
scripts/               serve_web.bat, generate_icons.py
third_party/           Submodules and vendored code. Do not edit here
VERSION                Project version: X.Y.Z or X.Y.Z-WIP
CHANGELOG.md           Release notes, git-cliff format (cliff.toml)
CONTRIBUTING.md        How to send a change
```

## Build & Configuration

Requires the submodules (`git submodule update --init --recursive`). Windows `vs` presets need Visual Studio 2026; `windows-ninja-*` need Ninja and an MSVC x64 developer shell. Linux and macOS use Ninja. Web needs Ninja and `EMSDK` set.

Configure presets are named `<platform>-<profile>`:

| Platform | `dev` | `ci` | `dist` |
| --- | --- | --- | --- |
| `windows-vs` | yes | strict warnings | LTO, no tests |
| `windows-ninja`, `linux`, `macos` | yes | strict warnings + clang-tidy | LTO, no tests |
| `web` | yes, no tests | not available | LTO, no tests |

On Linux, a `ci` preset with clang-tidy needs Clang 19 or newer (`-DCMAKE_CXX_COMPILER=clang++-19`). To build it with GCC, pass `-DSORTLY_ENABLE_CLANG_TIDY=OFF`.

Build presets add the configuration: `-debug`, `-release`, and `-relwithdebinfo` for native `dev`. `dist` has a single build preset with no suffix.

```bash
# Development
cmake --preset windows-vs-dev
cmake --build --preset windows-vs-dev-debug

# Strict warnings (run before finishing)
cmake --preset windows-vs-ci
cmake --build --preset windows-vs-ci-debug

# Web, then serve on http://localhost:8080 (Windows)
cmake --preset web-dev
cmake --build --preset web-dev-debug
.\scripts\serve_web.bat
```

Output goes to `build/<preset>/`. Options: `SORTLY_ENABLE_UNIT_TESTS` (ON), `SORTLY_STRICT_WARNINGS`, `SORTLY_ENABLE_CLANG_TIDY`, `SORTLY_ENABLE_LTO`, `SORTLY_ENABLE_EMSCRIPTEN`, `SORTLY_NATIVE_FRAME` (desktop: the system's title bar) (all OFF). Tests and clang-tidy cannot be enabled for web builds.

Sources are collected with `GLOB_RECURSE CONFIGURE_DEPENDS`, so new `.cpp` files need no CMake edit.

## Compiler Warnings

Set by `sortly_configure_warnings()` in `cmake/helpers/build_helpers.cmake`. `SORTLY_STRICT_WARNINGS=ON` (`ci` and `dist`) turns them into errors.

- **GCC and Clang:** `-Wall -Wextra -Wpedantic -Wshadow -Wnon-virtual-dtor -Wold-style-cast -Wcast-align -Woverloaded-virtual -Wconversion -Wsign-conversion -Wnull-dereference -Wdouble-promotion -Wformat=2`
- **Clang only:** `-Wno-missing-designated-field-initializers`
- **GCC only:** `-Wmisleading-indentation -Wduplicated-cond -Wduplicated-branches -Wlogical-op -Wuseless-cast -Wno-missing-field-initializers`
- **MSVC:** `/W4 /w14062 /w14242 /w14254 /w14263 /w14265 /w14287 /w14296 /w14311 /w14546 /w14555 /w14826 /w14928 /wd4127`, plus `/permissive-` from `sortly_configure_compiler()`

Fix the cause of a warning. Do not silence it or relax these flags without approval.

## Testing

GoogleTest, two executables: `SortlyCoreTests` (`tests/core/`, links `Sortly::Core`) and `SortlyUiTests` (`tests/ui/`, links `Sortly::Ui`). Add tests as `test_<subject>.cpp` in the folder of the library under test, with `TEST(<Subject>Test, <Behavior>)`; they are picked up automatically.

```bash
# Full suite (build the matching preset first)
ctest --preset windows-vs-dev-debug
# Filter by name
ctest --preset windows-vs-dev-debug -R LayoutSolver
```

`ci` test presets follow the same naming, for example `windows-vs-ci-debug`.

## Continuous Integration

`.github/workflows/sortly-build.yml` runs on pushes and pull requests to `main`:

- Linux Debug with `linux-ci`, once with Clang 19 and clang-tidy and once with GCC.
- Linux Release with `linux-dev`. It is not strict because GCC 13 reports false `-Wnull-dereference` warnings inside standard and third-party headers.
- Windows Debug and Release with `windows-vs-ci`.
- Web with `web-dist`.

On `main`, the same workflow then publishes that web build to GitHub Pages, only if every job passed.

## Code Quality

- **pre-commit** (`.pre-commit-config.yaml`): whitespace, LF endings, YAML/JSON/TOML/XML checks, markdownlint, yamlfmt (`.github/`), codespell, actionlint. Run `pre-commit run --files <files>`.
- **clang-tidy** (`.clang-tidy`): needs `compile_commands.json`, which only Ninja presets generate. Run `clang-tidy -p build/<ninja-preset> <file>` or build a Ninja `ci` preset.
- **C++ formatting:** there is no `.clang-format`. Do not run `clang-format`; follow `.editorconfig` and the surrounding code.

## Coding Conventions

- **Naming:** types and enum values `PascalCase`; functions, variables and public fields `camelCase`; private members `m_PascalCase`; constants `kPascalCase`; function-local statics `s_camelCase`; interfaces `IName`; macros `SORTLY_*`.
- **Files:** `PascalCase.hpp` / `PascalCase.cpp`. Start each with the copyright and `SPDX-License-Identifier: MIT` lines used across the project.
- **Namespaces:** `Sortly`, `Sortly::ui`, `Sortly::ui::layout`, `Sortly::animation`. File-local code goes in an anonymous namespace.
- **Headers:** `#pragma once`. Shared headers go in `include/Sortly/` of their library; headers of concrete panels and windows stay in `libs/ui/src/Panels/`.
- **Include order:** own header, `"Sortly/..."`, private headers, third-party, standard library, with a blank line between groups.
- **Format:** 4 spaces in C++, 2 in CMake, JSON and YAML. Opening braces on their own line for types, functions and control flow; on the same line for namespaces and lambdas.
- **API style:** `[[nodiscard]]` on queries, `std::span` and `std::string_view` for non-owning parameters, `///` Doxygen comments. Comments explain why, not what.
- **Errors:** report expected failures through return values (`SessionResult`, `RunError`, `std::optional`), not exceptions.
- **Logging:** `VIGIL_LOG_*` macros. No `std::cout` or `printf`.
- **UI:** take theme colors from `Theme/Palette.hpp` and sizes from the helpers in `Scaling.hpp`; avoid new hard-coded colors and unscaled pixels.
- **CMake:** reuse the `sortly_*` helpers for new targets.

## Common Changes

- **New sorting algorithm:** it is added in the `sortrace` repository, not here: implementation, `AlgorithmType` value, registry entry and `factory.hpp` case. Then update the submodule. The algorithm list in the UI comes from `sortrace::algorithms()`.
- **New palette color:** add the enumerator in `Palette.hpp` and the matching entry in `Palette.cpp`, in the same order. Keep `Count` last.
- **New built-in theme:** add a JSON file to `assets/themes/`. CMake embeds it; the limit is 16,000 bytes per file.
- **New section:** add it to `Section` and `kSections` (`Menu/Sections`), draw its content in `libs/ui/src/Panels/Sections/` and add its case to `drawSection()`. A `tool` section sits behind "More".
- **New action or shortcut:** add the `AppCommand`, handle it in `GuiApplication` or `applyRunCommand()` (the switch in `Commands.cpp` must list every command) and add its binding in `Shortcuts.cpp`.
- **New workspace panel:** an `IPanel` in `libs/ui/src/Panels/` and one `m_Workspace.add()` in the `Shell` constructor.
- **New separate window:** draw inside `ui::ToolWindow`, and add the command or button that opens it.
- **Sizes and the narrow layout:** `Layout/Metrics.hpp`.

## Workflow & Skills

Invoke a skill only when the task type calls for it.

- **Complex tasks and new features:** use `brainstorming` before writing code, then `writing-plans`. Save the plan in `docs/plans/` and wait for the user's explicit approval before implementing.
- **Implementation:** use `test-driven-development`. Write the tests first when possible.
- **Small fixes:** resolve minor fixes and isolated adjustments directly, without a plan.
- **Debugging:** use `systematic-debugging` for build failures, test failures or unexpected behavior. Identify the root cause before changing code.
- **Documentation:** always use `humanizer` when creating or editing documentation for people: README, guides, public docs and API comments.

## Git & Quality Rules

Before finishing a task:

1. Build with strict warnings (a `ci` preset) and introduce no new warnings.
2. Run the full test suite.
3. Run the relevant formatters and linters on the modified files.
4. Show `git status`, summarize the changes and propose Conventional Commits messages. Wait for the user's approval.

If a check cannot run, say which one and why.

- Never run `git commit` without the user's explicit authorization.
- Never run `git push`, under any circumstances.
- Never add AI co-authorship trailers (`Co-Authored-By` or similar).
- Commit types accepted by the hook: `feat`, `fix`, `docs`, `style`, `refactor`, `perf`, `test`, `build`, `ci`, `chore`, `revert`.
