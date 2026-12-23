# ==============================================================================
#  SORTLY - UI LIBRARY
# ==============================================================================
#  Description: Dear ImGui interface (theme, panels, widgets, main loop).
#
#  Copyright (c) 2026 @DMsuDev. Licensed under the MIT License.
#  See LICENSE file in the project root for full license text.
# ==============================================================================

include("${SORTLY_BASE_FOLDER}/cmake/dependencies/gui.cmake")

file(GLOB_RECURSE SORTLY_UI_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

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
#  UI Library Target
# ------------------------------------------------------------------------------
add_library(SortlyUi STATIC ${SORTLY_UI_SRC})
add_library(Sortly::Ui ALIAS SortlyUi)

# The generated directory is PUBLIC so the platform backends can include Logo.hpp.
target_include_directories(SortlyUi
  PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${_gen_dir}"
)

target_link_libraries(SortlyUi
  PUBLIC
    Sortly::Core
    Sortly::ImGui
    Sortly::ImPlot
    nlohmann_json::nlohmann_json
  PRIVATE
    Sortly::StbImage
)

# ------------------------------------------------------------------------------
#  Configure UI Library
# ------------------------------------------------------------------------------
sortly_configure_platform(SortlyUi)
sortly_configure_compiler(SortlyUi)
sortly_configure_warnings(SortlyUi)
sortly_strip_dead_code(SortlyUi)

set_target_properties(SortlyUi PROPERTIES FOLDER "Sortly/Libs")
