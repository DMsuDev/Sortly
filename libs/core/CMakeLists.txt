# ==============================================================================
#  SORTLY - CORE LIBRARY
# ==============================================================================
#  Description: Platform-agnostic core (logic, models, theme, panels, widgets).
#
#  Copyright (c) 2026 @DMsuDev. Licensed under the MIT License.
#  See LICENSE file in the project root for full license text.
# ==============================================================================

include("${SORTLY_BASE_FOLDER}/cmake/dependencies/gui.cmake")

file(GLOB_RECURSE SORTLY_CORE_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

set(_gen_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")

# ------------------------------------------------------------------------------
#  Embedded Assets
# ------------------------------------------------------------------------------
file(GLOB SORTLY_BUILTIN_THEMES CONFIGURE_DEPENDS "${SORTLY_BASE_FOLDER}/assets/themes/*.json")
list(SORT SORTLY_BUILTIN_THEMES)

sortly_embed_text_files(kBuiltinThemes Sortly::ui
  "${_gen_dir}/Sortly/Theme/BuiltinThemes.hpp"
  ${SORTLY_BUILTIN_THEMES})

sortly_embed_binary("${CMAKE_CURRENT_SOURCE_DIR}/resources/logo.png"
  kLogo "${_gen_dir}/Sortly/Logo.hpp")

# ------------------------------------------------------------------------------
#  Core Library Target
# ------------------------------------------------------------------------------
add_library(SortlyCore STATIC ${SORTLY_CORE_SRC})
add_library(Sortly::Core ALIAS SortlyCore)

# The generated directory is PUBLIC so the platform backends can include Logo.hpp.
target_include_directories(SortlyCore
  PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${_gen_dir}"
)

target_compile_definitions(SortlyCore PRIVATE
  SORTLY_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
  SORTLY_VERSION_MINOR=${PROJECT_VERSION_MINOR}
  SORTLY_VERSION_PATCH=${PROJECT_VERSION_PATCH}
  SORTLY_VERSION_PRERELEASE="${SORTLY_VERSION_PRERELEASE}"
  $<$<CONFIG:Debug>:SORTLY_DEBUG>
)

target_link_libraries(SortlyCore
  PUBLIC
    sortrace::sortrace
    Sortly::ImGui
    Sortly::ImPlot
    vigil::vigil
    Foundry::Foundry
    nlohmann_json::nlohmann_json
  PRIVATE
    Sortly::StbImage
)

# ------------------------------------------------------------------------------
#  Configure Core Library
# ------------------------------------------------------------------------------
sortly_configure_platform(SortlyCore)
sortly_configure_compiler(SortlyCore)
sortly_configure_warnings(SortlyCore)
sortly_strip_dead_code(SortlyCore)

set_target_properties(SortlyCore PROPERTIES FOLDER "Sortly/Libs")
