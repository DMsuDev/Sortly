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

add_library(SortlyCore STATIC ${SORTLY_CORE_SRC})
add_library(Sortly::Core ALIAS SortlyCore)

target_include_directories(SortlyCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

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
)

sortly_configure_platform(SortlyCore)
sortly_configure_compiler(SortlyCore)
sortly_configure_warnings(SortlyCore)
sortly_strip_dead_code(SortlyCore)
set_target_properties(SortlyCore PROPERTIES FOLDER "Sortly/Libs")
