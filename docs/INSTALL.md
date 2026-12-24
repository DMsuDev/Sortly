# Install Sortly

To try Sortly without installing anything, open the [web demo](https://dmsudev.github.io/Sortly/).

## Download a release

Each [release](https://github.com/DMsuDev/Sortly/releases/latest) has these packages, with a `.sha256` file next to each one:

| Package                             | How to run it                             |
| ----------------------------------- | ----------------------------------------- |
| `Sortly-<version>-windows-x64.zip`  | Unzip it and run `Sortly.exe`             |
| `Sortly-<version>-linux-x64.tar.gz` | Extract it and run `Sortly`               |
| `Sortly-<version>-web.zip`          | Unzip it and serve it with any web server |

There is no macOS package, so on macOS you build from source.

## Build from source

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

## Build for desktop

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

### System title bar

Sortly draws its own title bar. To use the one of your system instead, add `-DSORTLY_NATIVE_FRAME=ON` when you configure any desktop preset:

```bash
cmake --preset linux-dev -DSORTLY_NATIVE_FRAME=ON
cmake --build --preset linux-dev-release
```

CMake remembers the value, so pass `-DSORTLY_NATIVE_FRAME=OFF` to go back. Wayland always uses the system's title bar.

## Build for WebAssembly

Set the `EMSDK` environment variable, then:

```bash
cmake --preset web-dev
cmake --build --preset web-dev-debug
```

Serve the folder with any static server, for example `python -m http.server 8080 --directory build/web-dev/bin/Debug`, and open `http://localhost:8080`. On Windows, `.\scripts\serve_web.bat` does the same with Emscripten's `emrun`.

## Presets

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
