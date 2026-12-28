# AGENTS.md

Instructions for AI agents working on Sortly. The mandatory rules are in [Workflow & Skills](#workflow--skills) and [Git & Quality Rules](#git--quality-rules).

## Project Overview

Sortly is a sorting algorithm visualizer for desktop (Windows, Linux, macOS) and web (WebAssembly). Each algorithm runs once and records its operations; the UI then replays that recording forward or backward.

- **Language:** C++23, compiler extensions off, no C++ modules.
- **Own libraries (submodules):** `sortrace` (algorithms, recording, playback), `foundry` (utilities), `vigil` (logging).

## Architecture

The code is split into two static libraries. `libs/core` (`Sortly::Core`) holds logic and models and links no ImGui, GLFW or OpenGL. `libs/ui` (`Sortly::Ui`) holds the interface and builds on it.

Frame order (`GuiApplication::tickFrame()`): poll events → rescale if the display scale changed → execute posted commands → theme update → `RunController::update()` → visuals update → `renderFrame()`.

Rules that hold the design together:

- Neither library depends on `apps/`, and `libs/core` never depends on `libs/ui`. Platform-specific code goes behind `Platform.hpp`; a new function there needs both a desktop and a web implementation.
- Computation stays separate from rendering. Logic goes in `libs/core`, where including ImGui does not compile.
- Panels post an `AppCommand` and `GuiApplication` executes it at the start of the next frame. New runs are queued with `requestStart()` and applied on the next `update()`, so sessions never change mid-frame.
- Panels draw their own content only. The workspace layout decides their position.
- All algorithms in a run sort the same dataset (same seed).
- `third_party/` holds submodules and vendored code. Do not edit it.
- Use the aliases in `SortTypes.hpp` (`SortValue`, `SortSession`, ...) instead of `sortrace::...<int>`.

## Build & Configuration

Requires the submodules (`git submodule update --init --recursive`). Windows `vs` presets need Visual Studio 2026; `windows-ninja-*` need Ninja and an MSVC x64 developer shell. Linux and macOS use Ninja. Web needs Ninja and `EMSDK` set.

Configure presets are named `<platform>-<profile>`: `windows-vs`, `windows-ninja`, `linux`, `macos` or `web`, with `dev`, `ci` (strict warnings, plus clang-tidy on Ninja) or `dist` (LTO, no tests). There is no `web-ci`.

On Linux, a `ci` preset with clang-tidy needs Clang 19 or newer (`-DCMAKE_CXX_COMPILER=clang++-19`). To build it with GCC, pass `-DSORTLY_ENABLE_CLANG_TIDY=OFF`.

Build presets add the configuration: `-debug`, `-release`, and `-relwithdebinfo` for native `dev`. `dist` has a single build preset with no suffix.

```bash
# Strict warnings (run before finishing)
cmake --preset windows-vs-ci
cmake --build --preset windows-vs-ci-debug

# Web, then serve on http://localhost:8080 (Windows)
cmake --preset web-dev
cmake --build --preset web-dev-debug
.\scripts\serve_web.bat
```

Output goes to `build/<preset>/`. Tests and clang-tidy cannot be enabled for web builds.

Sources are collected with `GLOB_RECURSE CONFIGURE_DEPENDS`, so new `.cpp` files need no CMake edit.

## Compiler Warnings

Set by `sortly_configure_warnings()` in `cmake/helpers/build_helpers.cmake`. `SORTLY_STRICT_WARNINGS=ON` (`ci` and `dist`) turns them into errors.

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

The table in `docs/CUSTOMIZATION.md` ("Extending the app") lists the files to edit for each kind of change. It leaves out:

- **New sorting algorithm:** in `sortrace` it needs the implementation, an `AlgorithmType` value, a registry entry and a `factory.hpp` case. The algorithm list in the UI comes from `sortrace::algorithms()`.
- **New section:** add it to `Section` and `kSections`. A `tool` section sits behind "More".
- **New action:** the switch in `Commands.cpp` must list every command.

## Workflow & Skills

Invoke a skill only when the task type calls for it.

Everything you generate that is not part of the project (specs, plans, audits, demos, notes) goes in `.claude/` and is never committed. That folder is local and ignores itself: if it is missing, create it with a `.gitignore` that contains only `*`.

- **Complex tasks and new features:** use `brainstorming` before writing code, then `writing-plans`. Save the spec in `.claude/specs/` and the plan in `.claude/plans/`, and wait for the user's explicit approval before implementing.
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
