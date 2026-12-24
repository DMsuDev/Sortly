# ==============================================================================
#  SORTLY - ROOT CMAKE CONFIGURATION
# ==============================================================================
#  Description: Main project orchestrator. Manages configuration options,
#               global build settings, internal dependencies, and subdirectories.
#
#  Copyright (c) 2026 @DMsuDev. Licensed under the MIT License.
#  See LICENSE file in the project root for full license text.
# ==============================================================================

cmake_minimum_required(VERSION 3.28)

# ------------------------------------------------------------------------------
#  Paths, Modules & Helpers
# ------------------------------------------------------------------------------
set(SORTLY_BASE_FOLDER      "${CMAKE_CURRENT_SOURCE_DIR}")
set(SORTLY_THIRD_PARTY_DIR  "${SORTLY_BASE_FOLDER}/third_party")

include("${SORTLY_BASE_FOLDER}/cmake/helpers/build_helpers.cmake")

# ------------------------------------------------------------------------------
#  Project Configuration
# ------------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

if(NOT DEFINED CMAKE_EXPORT_COMPILE_COMMANDS)
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()

# ------------------------------------------------------------------------------
#  Version
# ------------------------------------------------------------------------------
sortly_load_version(SORTLY_VERSION SORTLY_VERSION_CORE SORTLY_VERSION_PRERELEASE)

# ------------------------------------------------------------------------------
#  Project
# ------------------------------------------------------------------------------
project(Sortly
  LANGUAGES   CXX
  VERSION     ${SORTLY_VERSION_CORE}
  DESCRIPTION "Desktop & Web sorting algorithm visualizer"
)
message(STATUS "${PROJECT_NAME} version: ${SORTLY_VERSION}")

# Standard install directories (bin, lib, include, etc.)
include(GNUInstallDirs)

# ------------------------------------------------------------------------------
#  Configure Project
# ------------------------------------------------------------------------------
sortly_configure_cmake()
sortly_configure_project()

# ------------------------------------------------------------------------------
#  Project Options
# ------------------------------------------------------------------------------
option(SORTLY_ENABLE_LTO          "Enables Link Time Optimizations if possible"              OFF)
option(SORTLY_ENABLE_UNIT_TESTS   "Enable building unit tests"                               ON )
option(SORTLY_STRICT_WARNINGS     "Enable most available warnings and treat them as errors"  OFF)
option(SORTLY_ENABLE_CLANG_TIDY   "Run clang-tidy on Sortly targets"                         OFF)
option(SORTLY_ENABLE_EMSCRIPTEN   "Build Sortly targeting WebAssembly via Emscripten"        OFF)
option(SORTLY_NATIVE_FRAME        "Desktop: use the system's title bar, not Sortly's own"    OFF)

# ------------------------------------------------------------------------------
#  Option & Toolchain Guards
# ------------------------------------------------------------------------------
if(SORTLY_ENABLE_EMSCRIPTEN AND NOT EMSCRIPTEN)
  message(FATAL_ERROR
    "[Sortly] SORTLY_ENABLE_EMSCRIPTEN is ON, but CMake is not using the Emscripten toolchain.\n"
    "Configure with '-DCMAKE_TOOLCHAIN_FILE=$EMSDK/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake' "
    "or use the 'web-dev' / 'web-dist' CMake preset."
  )
endif()

if(EMSCRIPTEN AND NOT SORTLY_ENABLE_EMSCRIPTEN)
  message(FATAL_ERROR
    "[Sortly] Emscripten toolchain detected, but SORTLY_ENABLE_EMSCRIPTEN is OFF.\n"
    "Configure with '-DSORTLY_ENABLE_EMSCRIPTEN=ON' or use the 'web-dev' / 'web-dist' CMake preset."
  )
endif()

if(SORTLY_ENABLE_EMSCRIPTEN AND BUILD_SHARED_LIBS)
  message(FATAL_ERROR
    "[Sortly] BUILD_SHARED_LIBS is not supported when building for Emscripten.\n"
    "Configure with '-DBUILD_SHARED_LIBS=OFF'."
  )
endif()

if(SORTLY_ENABLE_EMSCRIPTEN AND SORTLY_ENABLE_UNIT_TESTS)
  message(FATAL_ERROR
    "[Sortly] SORTLY_ENABLE_UNIT_TESTS cannot be enabled when building for Emscripten.\n"
    "Configure with '-DSORTLY_ENABLE_UNIT_TESTS=OFF'."
  )
endif()

if(SORTLY_ENABLE_EMSCRIPTEN AND SORTLY_ENABLE_CLANG_TIDY)
  message(FATAL_ERROR
    "[Sortly] SORTLY_ENABLE_CLANG_TIDY is not supported with Emscripten sysroot flags.\n"
    "Configure with '-DSORTLY_ENABLE_CLANG_TIDY=OFF'."
  )
endif()

# ------------------------------------------------------------------------------
#  Output Directories & Installation Paths
# ------------------------------------------------------------------------------
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# Local build output directories (binaries, static/dynamic libs)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/${CMAKE_INSTALL_BINDIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/${CMAKE_INSTALL_LIBDIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/${CMAKE_INSTALL_LIBDIR}")

# ------------------------------------------------------------------------------
#  Emscripten Runtime Flags
# ------------------------------------------------------------------------------
if(SORTLY_ENABLE_EMSCRIPTEN)
  # Every object linked into the final binary (apps, libs, tests) must
  # be built with the same -pthread/-fexceptions settings.
  add_compile_options(-pthread -fexceptions)
  add_link_options(-pthread -fexceptions -sPTHREAD_POOL_SIZE=2)
endif()

# ------------------------------------------------------------------------------
#  Core Dependencies
# ------------------------------------------------------------------------------
include("${SORTLY_BASE_FOLDER}/cmake/dependencies/core.cmake")

# ------------------------------------------------------------------------------
#  Internal Libraries
# ------------------------------------------------------------------------------
add_subdirectory(libs/core)
add_subdirectory(libs/ui)

# ------------------------------------------------------------------------------
#  Test Infrastructure
# ------------------------------------------------------------------------------
include("${SORTLY_BASE_FOLDER}/cmake/helpers/test_helpers.cmake")

if(SORTLY_ENABLE_UNIT_TESTS)
  message(STATUS "Sortly: Tests suite execution is enabled.")
  enable_testing()
  include("${SORTLY_BASE_FOLDER}/cmake/dependencies/gtest.cmake")
  add_subdirectory(tests)
endif()

# ------------------------------------------------------------------------------
#  Applications
# ------------------------------------------------------------------------------
if(SORTLY_ENABLE_EMSCRIPTEN)
  add_subdirectory(apps/web)
else()
  add_subdirectory(apps/desktop)
endif()
