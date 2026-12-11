# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Conventional Commits](https://www.conventionalcommits.org/) and this project adheres to [Semantic Versioning](https://semver.org/).

## [0.6.0] - 2026-12-11

### 🚀 Features

- **gui**: Add global playback shortcuts and migrate to Vigil 0.9.0 ([e0da3be](https://github.com/DMsuDev/Sortly/commit/e0da3becf9cd17ded248e68c7905ad41ddaeb739))

  - Update `LogSystem::Init` to use the unified `Main` logger configuration and register `LogSystem::Shutdown()` via scope guard on exit.
  - Adjust default console log level based on debug/release build configuration.
  - Add global keyboard shortcuts for play/pause (`Space`), step navigation (`Left`/`Right`), and reset (`R`).
  - Clean up `GuiApplication` headers and normalize public method naming to `run()`.

- **theme**: Embed built-in themes at compile time and add new palettes ([36b1f1d](https://github.com/DMsuDev/Sortly/commit/36b1f1dba058ad5704fc174f976f9548234de02b))

  Generate a C++ header with all built-in theme JSONs during CMake configuration so themes work out of the box without filesystem lookups.

  - Add Nord Dark, Nord Light, and Sage Light themes, and refine Light theme contrast

- **web**: Implement Emscripten WebAssembly frontend and local dev server ([a66a045](https://github.com/DMsuDev/Sortly/commit/a66a0452367197a5b7fc8abadd596bc89fe77e89))

  Add the apps/web target using GLFW, OpenGL ES 3 / WebGL2, and Dear ImGui, along with a custom loading screen and local server helper.

  - Implement WebWindow and WebImGuiBackend with DPR scaling and canvas resize sync
  - Add HTML shell with animated node canvas and progress bar during WASM initialization
  - Add scripts/serve_web.bat to serve builds locally via emrun

### 🐛 Bug Fixes

- **ci**: Match executable casing in release workflow ([a2ace2d](https://github.com/DMsuDev/Sortly/commit/a2ace2d8a0424f7bb9d36a096a12821c1db4e07d))

  - Update binary filename in publish-release.yml to match the Sortly output target

- **desktop**: Prevent Windows exclusive fullscreen flicker and improve window logs ([b96f757](https://github.com/DMsuDev/Sortly/commit/b96f757d1249d50d36701b9f2ae4acbc6989a3ac))

  - Add 1px height offset on Windows borderless fullscreen to avoid DWM exclusive mode switch
  - Sync only runtime fonts during post-build and create an empty user themes directory
  - Refine window resize and state change log levels

- **cmake**: Disable missing-field-initializers warning on GCC ([0332f12](https://github.com/DMsuDev/Sortly/commit/0332f12f7468234d18502ec572b6718124383ed1))

### 🚜 Refactor

- **build**: Extract SortlyCore into libs/core ([45af3fb](https://github.com/DMsuDev/Sortly/commit/45af3fbef34374b3d4da0037ce219168db133e0d))

  - Move platform-agnostic code from apps/gui to libs/core and update include paths to Sortly/*
  - Move desktop entry point and platform backend to apps/desktop

- **ui**: Split UiKit into modular headers under Sortly/Kit ([1bacb67](https://github.com/DMsuDev/Sortly/commit/1bacb6787ad7b68b63b88f8bdf850939c8a3a299))

  - Separate UiKit into Buttons, Cards, Overlay, Scoped, and Text modules with an umbrella Kit.hpp
  - Update widgets and panels to include only the specific kit headers they use

- **core**: Decouple main loop into per-frame ticks for event-driven platforms ([4ca1c30](https://github.com/DMsuDev/Sortly/commit/4ca1c304829d9760183cc44f612822e94d861e28))

  Split the blocking application loop into init(), tickFrame(), and teardown() so browser platforms can drive rendering via requestAnimationFrame.

  - Add Platform::canToggleFullscreen() to hide fullscreen controls on Web
  - Skip custom resize border insets when using native frames or maximized windows

- **web**: Bundle coi-serviceworker locally and simplify deploy ([1c899f7](https://github.com/DMsuDev/Sortly/commit/1c899f7adda76bdfab1c1192abba02deb5b1a204))

  Ship coi-serviceworker.min.js inside apps/web/public/ so static builds are self-contained without external fetches at CI runtime.

  - Load coi-serviceworker.min.js directly in apps/web/shell.html
  - Remove curl fetch and sed HTML injection from deploy-web.yml

### ⚡ Performance

- **ui**: Optimize cornerGlow lookup and adopt string_view in Kit ([19160b0](https://github.com/DMsuDev/Sortly/commit/19160b0d091af25dfdd357445615cc0ef889fd5f))

  - Precompute trigonometric and fade tables for cornerGlow to avoid per-frame math
  - Use std::string_view across Text, Cards, Overlay, and Buttons APIs and add hand cursor feedback to pillButton

### 🛠️ Build System

- **cmake**: Isolate third-party dependency scopes and modernize target aliases ([3f8d014](https://github.com/DMsuDev/Sortly/commit/3f8d014865bad5626aaab0696f789d24c4c4514d))

  - Wrap dependency configurations in `block(SCOPE_FOR VARIABLES POLICIES)` with `CMP0077` enabled instead of polluting the CMake cache with `CACHE ... FORCE`.
  - Add `SYSTEM` and `EXCLUDE_FROM_ALL` to third-party subdirectories and `FetchContent` declarations to prevent unnecessary target builds and suppress external compiler warnings.
  - Replace redundant `Sortly::Vigil` and `Sortly::Foundry` wrapper aliases with upstream `vigil::vigil` and `Foundry::Foundry` targets, and define `glfw::glfw` and `nlohmann_json::nlohmann_json` aliases directly.

- **gui**: Unify cross-platform entry point and deduplicate target policies ([e597904](https://github.com/DMsuDev/Sortly/commit/e597904d1e0d20645e17c2bbcebbe5b8c50a897f))

  - Replace platform-specific `WinMain` boilerplate with a unified `main()` entry point using `/ENTRY:mainCRTStartup` on Windows GUI builds.
  - Consolidate compiler, platform, warning, and dead-code stripping helpers into a single target loop.
  - Rename the output executable from `sortly` to `Sortly` and use `copy_directory_if_different` for runtime assets.

- **gui**: Split application logic from platform backend library ([e51ec90](https://github.com/DMsuDev/Sortly/commit/e51ec90c7c9ac8b78966a1860c2889107cddf93d))

  - Separate `SortlyGuiLib` into `Sortly::App` (platform-agnostic application logic, models, and ImGui panels) and `Sortly::Platform` (desktop/web windowing and OS integration) to prepare for future WebAssembly builds and keep unit tests decoupled from native windowing dependencies.
  - Isolate `glfw::glfw` and `ntdll` linkage to the desktop platform target.

- **cmake**: Add Emscripten support and multi-platform presets ([b2f05b3](https://github.com/DMsuDev/Sortly/commit/b2f05b372e53c3655317809d5c633f99c4dc90b3))

  Reorganize CMake presets into composable configuration and platform profiles for Windows, Linux, macOS, and WebAssembly.

  - Add SORTLY_ENABLE_EMSCRIPTEN option with toolchain and flag guards
  - Configure Emscripten pthread/exception runtime flags and built-in GLFW/WebGL2 ports
  - Silence missing designated field initializer warnings on Clang

### 🔧 Maintenance

- **vigil**: Update subproject commit to c2672db ([cee2f2f](https://github.com/DMsuDev/Sortly/commit/cee2f2f56efe0a9c94dbf47533b5d8caf3b7bc7c))

- **cmake**: Remove `FindGLFW` module and disable C++20 modules option ([a23a2a2](https://github.com/DMsuDev/Sortly/commit/a23a2a21f5afdf2472e28d776b2a927543bebfd2))

- **core**: Add initial unit test suite for settings, comparison, and bar motion ([c389c7a](https://github.com/DMsuDev/Sortly/commit/c389c7a9364c43906e6b60cb7cec9f584139a87e))

  - Register the `tests/` subdirectory in the root `CMakeLists.txt` when `SORTLY_ENABLE_UNIT_TESTS` is enabled and link `SortlyTests` against `Sortly::GuiCore`.
  - Add unit tests covering `RunSettings` view and selection constraints, `RunComparison` metric winner and tie detection, and `BarMotion` swap interpolation and reset behavior.

- **third_party**: Bump foundry to v0.7.2 and vigil to v0.11.0 ([cdc2645](https://github.com/DMsuDev/Sortly/commit/cdc26459aeeeebed7ce2d1d3a4cb868e0e92f6ec))

- **licenses**: Fix double .txt extension in JetBrainsMono license filename ([e3d882f](https://github.com/DMsuDev/Sortly/commit/e3d882f33bd9dd47c7bec319a00fadc02320ee97))

- **assets**: Update JetBrainsMono license file formatting ([06442f0](https://github.com/DMsuDev/Sortly/commit/06442f04ad7f92f91bed6f48700facebe342dbdc))

- **lint**: Update pre-commit paths and markdownlint rules ([f349ceb](https://github.com/DMsuDev/Sortly/commit/f349ceb9ce600141bbed8e6793858e428372e4e5))

  Align codespell file patterns with the current directory structure and allow <sub> and <i> HTML elements in Markdown.

  - Update codespell paths to cover apps/, libs/, tests/, and scripts/
  - Ignore emrun and emsdk terms in codespell checks
  - Allow sub and i tags under MD033 for README captions

- **workflows**: Add GitHub Pages deployment and migrate CI to CMake presets ([d37be2f](https://github.com/DMsuDev/Sortly/commit/d37be2f0eabe534c4b816afc1d845262338ffd8e))

  Refactor build and release pipelines to use CMake presets and add automated WebAssembly deployment to GitHub Pages.

  - Add deploy-web.yml to build the Emscripten bundle with COOP/COEP service worker and deploy to GitHub Pages
  - Update sortly-build.yml and publish-release.yml to build desktop and WebAssembly targets via CMake presets
  - Optimize apt-get installations with --no-install-recommends across workflows

- **release**: Pin ubuntu-24.04 runner and add portable x86-64 flags ([bf8b61b](https://github.com/DMsuDev/Sortly/commit/bf8b61b93fca9e5b532712db259c0d125679acc5))

  Pin Linux runners to ubuntu-24.04 to control the baseline glibc version and pass -march=x86-64 -mtune=generic to ensure released Linux binaries remain portable across older x86-64 CPUs.

## [0.5.0] - 2026-12-03

### 🚀 Features

- **submodules**: Add `sortrace` submodule ([cd4a3a2](https://github.com/DMsuDev/Sortly/commit/cd4a3a2803a458096f505a1a174d4629fff62a6c))

- **logging**: Add vigil log sink for session management ([2cc53ed](https://github.com/DMsuDev/Sortly/commit/2cc53ed63dcf5566d628d3d5a61f36e2d3a61864))

- **cmake**: Add version and debug definitions for SortlyGuiLib ([904b11c](https://github.com/DMsuDev/Sortly/commit/904b11c1103a48ac2bbb2025fe524a7c85b9b31d))

- **cmake**: Add sortly_configure_platform function for OS-specific target definitions ([1f0f3ab](https://github.com/DMsuDev/Sortly/commit/1f0f3abd7de0aac1bc20fbf73bb5b9665e24d13f))

- **cmake**: Update SortlyGuiLib dependencies and add platform configuration for Windows ([ab70999](https://github.com/DMsuDev/Sortly/commit/ab70999f5a5ce8ca9e8ab76f6fa26093ce548d9e))

- **system**: Implement global scale management and system information retrieval ([d65f01b](https://github.com/DMsuDev/Sortly/commit/d65f01b1d143e74c2a90470a04467fe023c0591f))

- **Window**: Enhance window management with improved scaling and geometry handling ([b73c5ae](https://github.com/DMsuDev/Sortly/commit/b73c5aeb41ef475977af56ebdbd23fd69ef08670))

- **fonts**: Implement FontManager and FontRegistry for font handling and registration ([33251ae](https://github.com/DMsuDev/Sortly/commit/33251ae98271435160323b1716b91c0166435512))

- **theme**: Enhance ThemeManager with JSON theme handling and style management ([e6f2047](https://github.com/DMsuDev/Sortly/commit/e6f2047a34514a8be498860d8fb48a4fef53e113))

- **theme**: Implement theme handler registration and update theme JSON files ([8545d5c](https://github.com/DMsuDev/Sortly/commit/8545d5ce4a99087da22a1d0988831ca0201d6aa6))

  - Updated `UiTheme.hpp` to remove global scale variable and related functions.
  - Move UiTheme.hpp/cpp into the theme module.

- **palette**: Introduce centralized color palette ([51ef881](https://github.com/DMsuDev/Sortly/commit/51ef881a89d8eb99ea769c15b63f83072a180067))

  - Move the color definitions from UiTheme.hpp into a separate Palette API, centralizing color defaults and access.
  - Update theme handling and UI components to use the new palette API for color retrieval and modification.

- **cmake**: Add CMake presets for Visual Studio and Ninja builds ([0f79f1b](https://github.com/DMsuDev/Sortly/commit/0f79f1b40b60a32f2545c807e29542fe79f94ed2))

- **metrics**: Implement metrics and run comparison logic ([09e7f44](https://github.com/DMsuDev/Sortly/commit/09e7f44095dcb5da43d89099c78acc8bdb81661d))

  - Move `ui::formatMetric` definition into `Metric.hpp` and removed `RunMetrics.hpp`

### 🐛 Bug Fixes

- **gui**: Pin dataset size to the requested count ([80cafd0](https://github.com/DMsuDev/Sortly/commit/80cafd037701725640f2bffed97e7d24bcca3b6a))

- **gui**: Resolve pill button width mismatch and guard empty text views ([e051d30](https://github.com/DMsuDev/Sortly/commit/e051d30bc75f0442080830ecb054bfa8d0b7928a))

  Ensure pillButtonWidth measures the actual rendered icon glyph instead of relying on a hardcoded box size, preventing text clipping or misalignment. Additionally, guard text-drawing helpers against empty std::string_view instances whose null data pointers can trigger undefined behavior in ImGui.

  - Pass icon glyph to `pillButtonWidth()` and update its caller in `TopBarPanel`
  - Early-return on empty `std::string_view` in `rightAlignedText()` and `rightAlignedOnLine()`
  - Switch `statCard()` value parameter to `std::string_view` to avoid per-frame allocations

### 🚜 Refactor

- Remove sorting library and link to sortrace instead ([11b6976](https://github.com/DMsuDev/Sortly/commit/11b69760cc431d319f5a910e1225190bf931db43))

- **backend**: Adopt sortrace as the sorting backend ([1a6c3d4](https://github.com/DMsuDev/Sortly/commit/1a6c3d4fd070ff24d3e90433096b1847ffcb3cf6))

- **cmake**: Remove version header generation and associated library ([5e79ae9](https://github.com/DMsuDev/Sortly/commit/5e79ae9a9dedff1bdf471cb66811e1ed42ae39f2))

- **gui**: Simplify ImGuiLayer initialization and rescaling ([5043045](https://github.com/DMsuDev/Sortly/commit/50430453c28d79a4cf209a5d87fad58ea8f8f628))

- **theme**: Remove redundant theme handlers header ([9d323ae](https://github.com/DMsuDev/Sortly/commit/9d323aec8705ec9f0e61d5f983ac2ddf4a26e61b))

- **gui**: Update include directives and replace vigil headers with logging system ([4368a63](https://github.com/DMsuDev/Sortly/commit/4368a63a08b0a61f66d33090f51778b0b9a8777d))

- **gui**: Move `BarMotion` header into `Animation` folder ([1b7ca32](https://github.com/DMsuDev/Sortly/commit/1b7ca32e62cc8aa472c016a2375f78d2cd3f92d1))

- **gui**: Separate run state from visualization logic ([96839e6](https://github.com/DMsuDev/Sortly/commit/96839e6172af58c134322bef9575bdcb0d2fec99))

  - Extract run data and execution status into a dedicated `Run` model.
  - Introduce `RunError` to replace string-based error handling with typed error states.
  - Move bar motion, settled positions, and completion sweep into `RunVisuals`.
  - Manage visual state independently for each session.
  - Update `GuiApplication`, `UiContext`, and visualization widgets to use the new structure.
  - Simplify `RunController` by keeping playback and computation responsibilities separate from rendering animations.

- **app**: Simplify application lifecycle management ([76a22c5](https://github.com/DMsuDev/Sortly/commit/76a22c5d8ab4c1316237471a7f37e8b2f599b99a))

  - Remove the generic `Application` base class and integrate its lifecycle management into `GuiApplication`.
  - Move logging initialization and crash handler setup into `GuiApplication::Run()`.
  - Replace inherited lifecycle callbacks with dedicated `init()`, `loop()`, and `teardown()` methods.
  - Preserve exception handling and scope-based resource cleanup.

- **gui**: Split system platform backend and modernize scaling utilities ([100f433](https://github.com/DMsuDev/Sortly/commit/100f433f7c2bde9de8ab708648502543f7be15e7))

  - Separate platform-specific queries into `DesktopSystem.cpp` and shared state into `SystemCommon.cpp`
  - Remove global `using namespace` from `System.hpp` and clamp scale values to prevent invalid states
  - Add C++23 constrained `scaled`/`scaledPx` helpers and `_px` literal in `Scaling.hpp`

- **gui**: Decouple theme from sortrace and modernize array plot widget ([405d7e9](https://github.com/DMsuDev/Sortly/commit/405d7e9cb64adc1bc3e5dd0ddb4376119ea27472))

  Separate domain-specific operation coloring from the generic theme layer so UiTheme can be reused independently of the sorting engine. At the same time, simplify the ArrayPlot public API to resolve playback state internally instead of requiring callers to unpack highlight fields manually.

  - Move `operationColor()` from `UiTheme` into `ArrayPlot`
  - Rename `drawArrayPlot` to `arrayPlot` using `SortValue`, `ArrayPlotState`, and `ArrayPlotStyle`
  - Update `RunCard` to pass `ArrayPlotState` directly and use RAII style guards

- **gui**: Centralize hardcoded button colors in palette ([96921cc](https://github.com/DMsuDev/Sortly/commit/96921cc1350e856c03e5251271dd2c57c8effd02))

  - Add `ButtonPrimary*` and `Close*` semantic tokens to `Palette`
  - Replace hardcoded `ImVec4` colors in `UiKit` and `TopBarPanel` with palette lookups

- **gui**: Adopt C++23 std::to_underlying and std::format, fix missing header ([7b63868](https://github.com/DMsuDev/Sortly/commit/7b63868f19ec475aa8edcdb3ec6602b716377dc9))

  - Use `std::to_underlying` for enum indexing in `Metric.cpp`
  - Replace string concatenation with `std::format` in `VisualizationPanel`
  - Explicitly include and qualify `foundry::types::SemanticVersion` in `Window.cpp`

- **gui**: Introduce platform abstraction layer and consolidate desktop backend ([be7b950](https://github.com/DMsuDev/Sortly/commit/be7b950f0e261b165d76cf19e9af807d777a56e1))

  - Add `Platform.hpp` interface and unify GLFW/ImGui/OS queries into `platform/desktop/DesktopBackend.cpp`
  - Move internal `Window` and `ImGuiLayer` headers/sources into `src/platform/desktop/`
  - Decouple `GuiApplication` and `TopBarPanel` from direct `Window` and `ImGuiLayer` dependencies

- **gui**: Rename ImGuiLayer to ImGuiBackend ([dfa5db5](https://github.com/DMsuDev/Sortly/commit/dfa5db55cc5a5ad23cb51d07030f0fa5b0cf72dc))

### ⚡ Performance

- **gui**: Eliminate per-frame allocations and clean up minor issues ([2d86e43](https://github.com/DMsuDev/Sortly/commit/2d86e431e9b53967f68d811f10eba8617e607591))

  - Format algorithm checkbox labels into a stack buffer in `ControlsPanel`
  - Defer `std::random_device` seed generation to `RunSettings` constructor
  - Safely unwrap `findWinner()` optional in `SummaryPanel`
  - Add missing `<string>` include in `Metric.hpp`, deduplicate icon codepoint, and remove unused constant

### 🛠️ Build System

- Remove `sorting` library and related files ([438d050](https://github.com/DMsuDev/Sortly/commit/438d05005492008d9dbf3e85a415e96358433ca6))

- **cmake**: Integrate sortrace submodule and configure build options ([22c4467](https://github.com/DMsuDev/Sortly/commit/22c4467cb986b94558b32974fcf75f70678be368))

- **cmake**: Add clang-tidy configuration and CMake integration ([2aecce1](https://github.com/DMsuDev/Sortly/commit/2aecce11ab8d88a5a49b4b8e8d3200aac6098587))

  - .clang-tidy with curated checks (bugprone, modernize, readability, etc.)
  - WarningsAsErrors for critical diagnostics only
  - SORTLY_ENABLE_CLANG_TIDY CMake option (default OFF)
  - MSVC: pass --extra-arg=/EHsc for try/throw support

### 🔧 Maintenance

- **main**: Update Windows preprocessor directive to use OS_WINDOWS ([16598e2](https://github.com/DMsuDev/Sortly/commit/16598e29d1cc3095488a7be5925256cd4ac9819d))

- **Application**: Update version logging to use System::getSortlyVersion ([2a49feb](https://github.com/DMsuDev/Sortly/commit/2a49feb58cff70d7adfdd20b8df821423adc6d99))

- Update CHANGELOG ([1bbdb21](https://github.com/DMsuDev/Sortly/commit/1bbdb21a8e8b35e8ddbd1585f6d73b80d0f8e9fe))

### ◀️ Reverts

- **branding**: Revert logo to a single image and remove theme variant ([7f3e81e](https://github.com/DMsuDev/Sortly/commit/7f3e81ecdcb446be4938501e412a33601597524f))

## [0.4.0] - 2026-10-30

### 💥 Breaking Changes

- **sorting**: Make the pivot an element tracked by SortPlayback ([d21e3f8](https://github.com/DMsuDev/Sortly/commit/d21e3f8f168c4fd6bfed432ffb43aa3890eee5a2))

  SortPlayback follows the pivot through swaps and restores it on undo
  (LIFO history) instead of building a timeline in load().

> ⚠️ SortRecorder::pivot() takes (index, value),
clearPivot() is now releasePivot(), Step::clearPivot() is

### 🚀 Features

- **gui**: Adapt window and UI to monitor constraints ([7b40c7f](https://github.com/DMsuDev/Sortly/commit/7b40c7f2e1fa9604a23b44ea974e39f2c3334b88))

  - Fit window geometry and UI scale to each monitor.
  - Preserve fullscreen restoration and support native Wayland decorations.

- **gui**: Add borderless fullscreen and extract enter/leave helpers ([d31c908](https://github.com/DMsuDev/Sortly/commit/d31c90850ae911d8b809dd80065e46303a1f4fef))

- **playback**: Implement settled slots tracking and related tests ([c82952a](https://github.com/DMsuDev/Sortly/commit/c82952a4438712fb53de24e65ce970df3b8cdb09))

- **icons**: Add sun and moon icon definition and update codepoints ([ef39f86](https://github.com/DMsuDev/Sortly/commit/ef39f86b3adcb1cbf2a648532925bc64f38f801b))

- **theme**: Implement theme management with loading, applying, and updating functionalities ([5bb7ef4](https://github.com/DMsuDev/Sortly/commit/5bb7ef42b7d33ce896520e1ffb0422401224f753))

- **theme**: Integrate theme management and update UI components ([28cb0a7](https://github.com/DMsuDev/Sortly/commit/28cb0a796d153a90caa16d58bfb00779b918a358))

- **gui**: Use logo as theme switch ([4f85fe3](https://github.com/DMsuDev/Sortly/commit/4f85fe3ffddeccdabe3444e65fd804dca9f8f4cb))

  - Move theme switching to the Sortly logo badge.
  - Add hover and active feedback to the interactive badge.
  - Remove the redundant theme button from window controls.

- **ui**: Refactor `rightAlignedText` and new `rightAlignedOnLine` ([7c763ee](https://github.com/DMsuDev/Sortly/commit/7c763ee6b503e2b46908842cff556f7b95e1899c))

  - Update rightAlignedText to use std::string_view for improved performance

- **ui**: Add minPlaybackWidth and cardSideChrome functions for improved layout calculations ([15e679f](https://github.com/DMsuDev/Sortly/commit/15e679f1ea9d5ed05a466779e867baabe676ae0f))

### 🐛 Bug Fixes

- **algorithms**: Count every comparison in Bubble and Cocktail sort ([c47fd16](https://github.com/DMsuDev/Sortly/commit/c47fd1688fc940ac5d1d1e0f13249683ad6fe144))

  Both replaced the compare with a swap, so they undercounted comparisons
  and looked faster than they are. Port them to GeneratorSort: yield a
  compare before every decision and stop early when a pass makes no swap.

### 🚜 Refactor

- **sorting**: Add the Core authoring toolkit and a checked registry ([e6e8b98](https://github.com/DMsuDev/Sortly/commit/e6e8b9867ebb573b5ddf3f206a76fe84382da698))

  - Move Step, StepGenerator and GeneratorSort to src/Algorithms/Core,
    one header each.
  - Validate every yielded index and throw std::out_of_range, reported by
    SortSession as ComputeError::AlgorithmThrew.
  - Add AlgorithmMeta and GeneratorSortOf so an algorithm declares its
    name, complexity and description once (kMeta).
  - Build the registry from kMeta, add SortAlgorithmType::Count and a
    static_assert that the registry matches the enum, in order.
  - Expose complexity and description in AlgorithmInfo.
  - Add the Sorting.hpp umbrella header.

- **gui**: Use settled slots to identify placed bars ([cce0dbb](https://github.com/DMsuDev/Sortly/commit/cce0dbb1f87159f6e183eecf8d8d5406951df5de))

  - Replace the precomputed sorted target with playback state.
  - Account for bar motion before marking slots as placed.

- **gui**: Rename `buttonSize` to `calculateButtonSize` for clarity ([6434799](https://github.com/DMsuDev/Sortly/commit/643479982d48ba8a13ba24bed49704a67d03e7ad))

- **ui**: Replace procedural glyph drawing with Lucide icons ([d2be5d8](https://github.com/DMsuDev/Sortly/commit/d2be5d8bdbee5eb27873086e1822988400c13dd6))

  - Rename glyphButton to pillButton and glyphButtonWidth to calculatePillWidth.
  - Remove GlyphDrawFn and procedural drawing helpers (drawBrackets, drawGlyph, Glyph enum).
  - Update window controls and top bar panel to render icons via Lucide font strings.

- **gui**: Remove duplicated local UI helpers ([2cd9881](https://github.com/DMsuDev/Sortly/commit/2cd9881b7b9b15d6b8d873552ac543acb48e58d5))

- **ui**: Rename `calculatePillWidth` to `pillButtonWidth` for clarity ([9d28c8c](https://github.com/DMsuDev/Sortly/commit/9d28c8c24b892b0646c602bf57b9ef90baf657b5))

### 🔧 Maintenance

- **security**: Ignore third_party and build directories in CodeQL analysis ([02922f4](https://github.com/DMsuDev/Sortly/commit/02922f427cce5162d80bce5d1829cbb0775e4504))

- **gitignore**: Add pattern to ignore diff files ([1928521](https://github.com/DMsuDev/Sortly/commit/192852101f819b5b2f0e7f5e19cf6e70715d1cb7))

- **icons**: Add new icon definitions for UI enhancements ([5842f75](https://github.com/DMsuDev/Sortly/commit/5842f759bbad5869365c0f11f7301a965453397d))

- **gitattributes**: Update assets folder and theme configuration for line endings ([6031df0](https://github.com/DMsuDev/Sortly/commit/6031df02b44020f79b7c03549c6a26e7954098dd))

- **cmake**: Link nlohmann_json library to SortlyGuiLib ([cc83d96](https://github.com/DMsuDev/Sortly/commit/cc83d9628e17f97007100d41d0fcd2d549d4af51))

## [0.3.0] - 2026-10-29

### 🚀 Features

- **gui**: Add cornerGlow widget helper ([0ab28f3](https://github.com/DMsuDev/Sortly/commit/0ab28f34b7c2ecb8c14ebd666f16c82c559d1ac8))

- **gui**: Add BarMotion to animate bars between slots ([344d531](https://github.com/DMsuDev/Sortly/commit/344d531eba29834a8366aaae56387f06d02dec7e))

  Each bar keeps its identity: a Swap exchanges the slots of two bars and each one slides toward its new slot. Overwrites only change heights.

- **gui**: Paint plot bars by state ([95cb494](https://github.com/DMsuDev/Sortly/commit/95cb494468c1c14b47b9f2cc8f6ae7bc2cf61ee1))

  - Classify every bar as idle, placed, pivot or active and draw one batch per state
  - Remove the outline around active bars
  - Reuse the batch buffers between frames

- **gui**: Animate bars and track in-place values per run ([955f7c4](https://github.com/DMsuDev/Sortly/commit/955f7c4f46253c4b5227fdd4fa80b1c4e8c7d83f))

  - Each Run owns its BarMotion and a sorted copy of the dataset
  - Add the smoothMotion setting and RunController::setSmooth
  - Skip setDelayMs work when the delay did not change

- **gui**: Start in single view with 64 elements ([7ceb363](https://github.com/DMsuDev/Sortly/commit/7ceb363dbc50a7dcf3f6b03c2ee63fff9c0e06a5))

- **gui**: Add styled tooltips and popups ([1ab3fbc](https://github.com/DMsuDev/Sortly/commit/1ab3fbc335c9ffec2bfe33de92bea5a7ff666fb7))

  Replace ImGui::SetTooltip with ui::setTooltip and add a slim themed scrollbar.

- **gui**: Paint bars green with a sweep when a run finishes ([aa08a68](https://github.com/DMsuDev/Sortly/commit/aa08a6834b88a0f65a880dc6572ab066f14017cd))

  Add Run::sweepProgress(), a Sorted bar state and faint Y guides; remove the axes option.

- **gui**: Make RunCard responsive with side, inline and popup stats ([ba21f8d](https://github.com/DMsuDev/Sortly/commit/ba21f8d9d555865d9d65ad48ad2830541c63f263))

  Add maxUsefulCardHeight() and drop the 1-1-1 layout for three algorithms.

### 🐛 Bug Fixes

- **gui**: Keep bars idle until the run starts ([3045175](https://github.com/DMsuDev/Sortly/commit/30451755c1ee7d4ddd5d712b849bc5fbc7c8583a))

  - Split drawRunCard into header, body, stats column and footer
  - Add the corner glow and drive the statistics from kMetrics

- **gui**: Maintain pivot color during comparisons in ArrayPlot ([985f5ef](https://github.com/DMsuDev/Sortly/commit/985f5ef6fef73186124f13e360f1d2de07100060))

- **tests**: Include private headers for white-box tests in CMakeLists.txt ([4f855a9](https://github.com/DMsuDev/Sortly/commit/4f855a9eb952584a05d8048448f7b1934c6abdf5))

### 🚜 Refactor

- **build**: Simplify library source file management in CMakeLists.txt ([cf0ebeb](https://github.com/DMsuDev/Sortly/commit/cf0ebeb2332480c4133c73e4d1ec98de7c408a41))

### 🛠️ Build System

- **cmake**: Set WIN32_EXECUTABLE property for SortlyGui target ([4e27119](https://github.com/DMsuDev/Sortly/commit/4e27119cae13fc13f3a253d32657220d3cc65265))

## [0.2.0] - 2026-10-24

### 💥 Breaking Changes

- **sorting**: Read pivot value from the buffer and add clearPivot ([df68ead](https://github.com/DMsuDev/Sortly/commit/df68eada712078de6f67790c6aae131d1c2891ac))

### 🚀 Features

- **fonts**: Add new font files and update icon font path ([1bf8446](https://github.com/DMsuDev/Sortly/commit/1bf8446d0a88a56cde2c062211cfeb522cb8f4ef))

- **sorting**: Add SortPlayback::getPivotIndex ([35bcecb](https://github.com/DMsuDev/Sortly/commit/35bcecba3614b61f197f3ffc7ba1cd0e85fb4d16))

- **gui**: Keep the pivot bar marked while its partition runs ([bd9642d](https://github.com/DMsuDev/Sortly/commit/bd9642dd12213a85c2b0f00d4f92119a17665d97))

- **gui**: Replace the OS frame with a custom title bar ([f97d688](https://github.com/DMsuDev/Sortly/commit/f97d68876fdd67f360915117191e6b2252448a7f))

  Adds move, edge resize, minimize/maximize/fullscreen (F11). The view selector moves from the side panel to the top bar.

### 🐛 Bug Fixes

- **seedProvider**: Correct return type for random seed generation ([44f9d01](https://github.com/DMsuDev/Sortly/commit/44f9d015863c523c5fc8c950115dd9706cdea50e))

- **workflow**: Update branch name from `master` to `main` in CI build ([1063efa](https://github.com/DMsuDev/Sortly/commit/1063efadbc21afc215a17ae254c4eb59562484e0))

- **algorithms**: Clear the QuickSort pivot mark after each partition ([d8a5f11](https://github.com/DMsuDev/Sortly/commit/d8a5f11690f8d1591b35f0e2c4524cdcc6845b39))

- **release**: Ship assets with the binary and validate the tag against VERSION ([c530be9](https://github.com/DMsuDev/Sortly/commit/c530be9a27ae041f31022a9197a27d4453fabd81))

  The package copied Sortly instead of sortly and left out assets/, and passed an old SORTLY_BUILD_SHARED flag.

### 🚜 Refactor

- **release**: Disable unit tests in build ([c5ddb7c](https://github.com/DMsuDev/Sortly/commit/c5ddb7c66a0b350ca7502d13499ffdaa1a8b5eec))

- **gui**: Use foundry paths and bundled Inter fonts ([6c493a3](https://github.com/DMsuDev/Sortly/commit/6c493a31557fd9241f11101659ae480650d97d0a))

- **gui**: Split ImGui setup out of GlfwWindow into ImGuiLayer ([b21c366](https://github.com/DMsuDev/Sortly/commit/b21c366e4d2634a1a273a14fe9f736916d9696a1))

- **gui**: Rename `GlfwWindow` to `Window` ([f6e8ced](https://github.com/DMsuDev/Sortly/commit/f6e8ced0f6421d8f76bf99d0fc395af380c680b9))

- **gui**: Tidy Application interface and entry points ([c0d7f60](https://github.com/DMsuDev/Sortly/commit/c0d7f60e333a9b7dcbe3aa5a9145f36be0d775be))

- **cmake**: Disable strict warnings and update asset copying for SortlyGui ([babe963](https://github.com/DMsuDev/Sortly/commit/babe963ce7eaa25bfe7012e7eaea0add424ecf2a))

- **algorithms**: Improve median-of-three pivot selection in QuickSort ([bd45a91](https://github.com/DMsuDev/Sortly/commit/bd45a91ccbba78b0c306ebdb3a32029826a710a3))

- **gui**: Add ScopedFont/ScopedColor and shared UiKit widgets ([b2ab064](https://github.com/DMsuDev/Sortly/commit/b2ab0643c2736aed5ae27ec72d33b44004277666))

  Also adds glyphButton, verticalDivider and compactButtonHeight, and fixes formatCount's int-based loop.

### 🔧 Maintenance

- **build**: Fix stale path filters and keep every main run ([0c11a75](https://github.com/DMsuDev/Sortly/commit/0c11a75544944f181688e2268e1be4ff1fc647ed))

- **codeql**: Analyze apps and libs, run on push, PR and monthly ([24713e6](https://github.com/DMsuDev/Sortly/commit/24713e6335a58db05b6dfa75043a2e57da3012e5))

- **dependabot**: Track git submodules and use the chore(deps) prefix ([b4e95f9](https://github.com/DMsuDev/Sortly/commit/b4e95f9539da6631e04c67e70a04efd74c8b230e))

## [0.1.0] - 2026-10-16

### 💥 Breaking Changes

- **sorting**: Flatten module layout and fix playback/session bugs ([f6277bc](https://github.com/DMsuDev/Sortly/commit/f6277bc888ec6321bfc1996b7ad328e8d2fd4911))

  Collapse the 7 near-empty folders into Algorithms, Data and Operations, and make the concrete algorithms private (src/), reachable only through SortAlgorithmFactory. SortSession.hpp moves to the module root.

  Fix several bugs found along the way:
  - SortPlayback aliased the session's DataSet through a raw pointer, so playback sorted the dataset itself and later recomputations ran on already-sorted data. It now owns its buffer, which also lets SortSession use the defaulted move.
  - stop() left the buffer half-sorted, and a manual stepForward() left the state Stopped, which made stepBackward() fail.
  - BubbleSort underflowed size_t on empty input; both algorithms now emit exactly one terminal Sorted operation.
  - std::clamp could be called with an inverted range (UB).

  Report failures through return values instead of only logs: add SortSession::ComputeError, validate operation indices once in SortPlayback::load(), and demote expected conditions from ERROR/WARN to DEBUG.

> ⚠️ BubbleSort/CocktailSort headers are no longer public; SortAlgorithmType moved into SortAlgorithmFactory.hpp; getData() returns std::span; SortPlayback::bind()/loadOperations()/restoreInitialState() are replaced by load()/clear(); SortSession::getMutableDataSet() is removed; public headers moved out of detail/, Metrics/, Playback/ and Session/.

### 🏗️ Project Setup

- **project**: Scaffold initial project chore ([07a133e](https://github.com/DMsuDev/Sortly/commit/07a133e32006e785491b5585cb42ddda8108f239))

### 🚀 Features

- **gui**: Add sorting visualizer UI built on ImGui and ImPlot ([ca03abd](https://github.com/DMsuDev/Sortly/commit/ca03abdeb39bc787aee5716607cf12d8c59a0bc8))

  Replace the placeholder window with the real app interface. You can now pick an algorithm and a dataset size, generate a run, and watch the values being sorted bar by bar, with live statistics and play, pause and step controls.

  The app is now split into a reusable part and a thin launcher, and it ships with its icon font. The executable is now called Sortly instead of sortly.

- **sorting**: Add Selection, Insertion, Quick, Merge, Heap and Shell sort ([3f27893](https://github.com/DMsuDev/Sortly/commit/3f27893b1a315a77e5b7f0f41f4a5621c75b5f22))

  - Introduce coroutine-based StepGenerator and GeneratorSort base class, allowing algorithms to yield steps sequentially using C++20 co_yield.
  - Add 6 new sorting algorithms: Selection, Insertion, Quick, Merge, Heap, and Shell sort.
  - Extend SortAlgorithmType and factory mappings, and initialize Vigil globally for test execution while cleaning up redundant tests.

- **gui**: Add multi-algorithm comparison views, playback controls, and summary panel ([70b68a1](https://github.com/DMsuDev/Sortly/commit/70b68a15e4273baf419950f1c3b0abcb417592ba))

  - Add multi-slot comparison support (Single, Compare 2, 3, and 4 views) and update RunController to manage and synchronize multiple algorithm sessions.
  - Implement RunCard, SummaryPanel, and PlaybackControls for real-time comparative metrics, side-by-side array plots, and global animation playback/speed control.
  - Extend UI theme, icons, and layout handling in GuiApplication to support flexible multi-panel docking (Left, Fill, Right).

### 🐛 Bug Fixes

- **gui**: Harden cross-platform behavior and improve run feedback ([ff8f798](https://github.com/DMsuDev/Sortly/commit/ff8f798564abbfe645da3caee19c9a8deab009e2))

  - Scale the UI with the display and locate fonts and icons across platforms
  - Add macOS OpenGL compatibility and keep the initial window within the screen
  - Cap frame delta time to prevent playback jumps after a stalled frame
  - Report session and computation errors directly in the GUI
  - Write diagnostics to a log file when no console is available
  - Defer run replacement between frames and let RunController own its session
  - Reuse the same dataset between runs, with an option to reshuffle it
  - Move panel layout into GuiApplication and compact the statistics cards
  - Apply compiler warnings to the GUI library and remove an unused dependency
  - Restore the executable name to sortly

### 🚜 Refactor

- Remove CLI application and related dependencies. ([ff76a51](https://github.com/DMsuDev/Sortly/commit/ff76a51b744dda21378d26d5ad0df03a8db56601))

- Remove app library and related files ([0e2a28f](https://github.com/DMsuDev/Sortly/commit/0e2a28f719f417cc49d79778f72db42923689f61))

- **changelog**: Update commit parser for project setup to include chore ([f72c5f2](https://github.com/DMsuDev/Sortly/commit/f72c5f2fb41e3b30321ad8ee312c40dd105ae8ef))

### 🛠️ Build System

- **third_party**: Add submodules for Foundry, GLFW, and Vigil ([a21024b](https://github.com/DMsuDev/Sortly/commit/a21024b81a65c8e926e98ccad8f397ee4a77d1a4))

### 🔧 Maintenance

- **workflow**: Include additional paths for build triggers ([a08ee51](https://github.com/DMsuDev/Sortly/commit/a08ee51b748923220e18e57ac8b9433228590252))

- Add initial changelog documenting project changes and versioning ([01a6ae5](https://github.com/DMsuDev/Sortly/commit/01a6ae54cbdebe7b5fa4eedec44d47372d2af614))

<!-- generated by git-cliff -->
